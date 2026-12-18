package game.raznos.city;

import android.app.*;
import android.content.*;
import android.media.*;
import android.hardware.*;
import android.opengl.GLSurfaceView;
import android.os.Bundle;
import android.text.InputType;
import android.view.*;
import android.widget.*;
import javax.microedition.khronos.opengles.GL10;
import javax.microedition.khronos.egl.EGLConfig;

public class Main extends Activity implements GLSurfaceView.Renderer,SensorEventListener {
    static { System.loadLibrary("raznos"); }
    private native boolean init(String root,boolean hasGyro);
    private native void motion(float yaw,float pitch);
    private native boolean tracking();
    private SensorManager sensors;
    private Sensor gyro;
    private long gyroTime;
    private volatile boolean listening,active;
    private void listen(boolean enable){
        if(!active) enable=false;
        if(enable==listening||gyro==null)return;
        gyroTime=0;
        if(enable)listening=sensors.registerListener(this,gyro,SensorManager.SENSOR_DELAY_GAME);
        else{ sensors.unregisterListener(this);listening=false; }
    }
    public void onAccuracyChanged(Sensor s,int value){}
    public void onSensorChanged(SensorEvent event){
        long now=event.timestamp,then=gyroTime;gyroTime=now;
        if(!listening||then==0||now<=then||now-then>100000000L)return;
        float dt=(now-then)*1e-9f;
        float x=event.values[0],y=event.values[1];
        int rotation=getWindowManager().getDefaultDisplay().getRotation();
        float horizontal=rotation==Surface.ROTATION_90?-x:rotation==Surface.ROTATION_270?x:rotation==Surface.ROTATION_180?y:-y;
        float vertical=rotation==Surface.ROTATION_90?y:rotation==Surface.ROTATION_270?-y:rotation==Surface.ROTATION_180?x:-x;
        float yaw=Math.abs(horizontal)<.012f?0:horizontal*dt;
        float pitch=Math.abs(vertical)<.012f?0:vertical*dt;
        if(yaw!=0||pitch!=0)view.queueEvent(()->motion(yaw,pitch));
    }
    private native void resize(int w,int h);
    private native void touch(int action,int id,float x,float y);
    private native void back();
    private native void suspendGame();
    private native void setField(int field,String value);
    private native int draw(float dt,short[] pcm);
    private GLSurfaceView view;
    private AudioTrack output;
    private final short[] pcm=new short[4410];
    private volatile long last;
    private boolean done;

    private void immersive(){
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY |
            View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION |
            View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN |
            View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
    }
    public void onWindowFocusChanged(boolean focused){
        super.onWindowFocusChanged(focused);
        if(focused) immersive();
    }
    protected void onCreate(Bundle b){
        super.onCreate(b);
        immersive();
        sensors=getSystemService(SensorManager.class);
        gyro=sensors==null?null:sensors.getDefaultSensor(Sensor.TYPE_GYROSCOPE);
        view=new GLSurfaceView(this);
        view.setKeepScreenOn(true);
        view.setEGLContextClientVersion(3);
        view.setEGLConfigChooser(8,8,8,8,24,0);
        view.setPreserveEGLContextOnPause(true);
        view.setRenderer(this);
        view.setOnTouchListener((v,e)->{
            int a=e.getActionMasked();
            if(a==MotionEvent.ACTION_CANCEL){view.queueEvent(()->touch(3,0,0,0));return true;}
            boolean move=a==MotionEvent.ACTION_MOVE;
            int action=move?2:(a==MotionEvent.ACTION_DOWN || a==MotionEvent.ACTION_POINTER_DOWN?0:1);
            for(int i=0;i<e.getPointerCount();i++){
                if(!move && i!=e.getActionIndex()) continue;
                int id=e.getPointerId(i);
                float x=e.getX(i)/v.getWidth(),y=e.getY(i)/v.getHeight();
                view.queueEvent(()->touch(action,id,x,y));
            }
            return true;
        });
        FrameLayout root=new FrameLayout(this);
        root.addView(view,new FrameLayout.LayoutParams(1,1,Gravity.CENTER));
        root.addOnLayoutChangeListener((v,l,t,r,bottom,ol,ot,or,ob)->{
            int w=r-l,h=bottom-t;
            if(w<=0||h<=0) return;
            w=Math.min(w,(int)(h*2.35f));
            h=Math.min(h,(int)(w/1.6f));
            FrameLayout.LayoutParams lp=(FrameLayout.LayoutParams)view.getLayoutParams();
            if(lp.width==w && lp.height==h) return;
            lp.width=w;lp.height=h;view.setLayoutParams(lp);
            int fh=Math.min(h,720);
            view.getHolder().setFixedSize(Math.round(w*(float)fh/h),fh);
        });
        setContentView(root);
        try{
            int size=AudioTrack.getMinBufferSize(44100,AudioFormat.CHANNEL_OUT_MONO,AudioFormat.ENCODING_PCM_16BIT);
            output=new AudioTrack(AudioManager.STREAM_MUSIC,44100,AudioFormat.CHANNEL_OUT_MONO,
                AudioFormat.ENCODING_PCM_16BIT,Math.max(size,16384),AudioTrack.MODE_STREAM);
            if(output.getState()!=AudioTrack.STATE_INITIALIZED){ output.release();output=null; }
        }catch(RuntimeException ignored){output=null;}
    }
    public void onSurfaceCreated(GL10 gl,EGLConfig config){
        if(!init(getFilesDir().getAbsolutePath(),gyro!=null)){
            done=true;
            runOnUiThread(()->{Toast.makeText(this,"Ошибка запуска OpenGL ES 3.0",Toast.LENGTH_LONG).show();finish();});
        }
    }
    public void onSurfaceChanged(GL10 gl,int w,int h){ if(h>0) resize(w,h); }
    public void onDrawFrame(GL10 gl){
        if(done) return;
        long now=System.nanoTime(),before=last;
        last=now;
        boolean requested=tracking();
        if(active&&requested!=listening)runOnUiThread(()->listen(requested));
        int n=draw(before==0?.016f:(now-before)*1e-9f,pcm);
        if(n<0){done=true;runOnUiThread(this::finish);}
        else if(output!=null && n>0) output.write(pcm,0,n,AudioTrack.WRITE_NON_BLOCKING);
    }
    protected void onPause(){
        active=false;listen(false);view.queueEvent(this::suspendGame);
        view.onPause();
        if(output!=null){output.pause();output.flush();}
        super.onPause();
    }
    protected void onResume(){
        super.onResume();active=true;immersive();last=0;
        if(output!=null) output.play();
        view.onResume();
    }
    protected void onDestroy(){
        if(output!=null) output.release();
        super.onDestroy();
    }
    public void onBackPressed(){view.queueEvent(this::back);}
    public void editField(int field,String value){
        runOnUiThread(()->{
            if(isFinishing()||isDestroyed()) return;
            EditText input=new EditText(this);
            input.setSingleLine(true);
            input.setInputType(InputType.TYPE_CLASS_TEXT|InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS|InputType.TYPE_TEXT_VARIATION_VISIBLE_PASSWORD);
            input.setText(value);input.selectAll();
            AlertDialog dialog=new AlertDialog.Builder(this)
                .setTitle(field==1?"Ник":field==2?"Код комнаты":"Адрес сервера")
                .setView(input).setNegativeButton("Отмена",null)
                .setPositiveButton("Готово",(d,which)->{
                    String s=input.getText().toString();
                    view.queueEvent(()->setField(field,s));
                }).create();
            input.requestFocus();
            dialog.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE);
            dialog.show();
        });
    }
    public void copy(String s){
        runOnUiThread(()->getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("РАЗНОС",s)));
    }
    public String paste(){
        try{
            ClipData c=getSystemService(ClipboardManager.class).getPrimaryClip();
            if(c!=null && c.getItemCount()>0 && c.getItemAt(0).getText()!=null)
                return c.getItemAt(0).getText().toString();
        }catch(RuntimeException ignored){}
        return "";
    }
}
