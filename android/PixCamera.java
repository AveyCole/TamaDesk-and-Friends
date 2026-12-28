package org.pocketv3;

import android.annotation.SuppressLint;
import android.content.Context;
import android.graphics.ImageFormat;
import android.hardware.camera2.*;
import android.hardware.camera2.params.StreamConfigurationMap;
import android.media.Image;
import android.media.ImageReader;
import android.os.*;
import android.util.Size;
import android.widget.Toast;
import java.nio.ByteBuffer;
import java.util.Collections;

/** An opt-in, foreground-only camera for the Pix's 320 by 240 sensor. */
final class PixCamera {
 private final ColorGame game;
 private final HandlerThread thread=new HandlerThread("Pix sensor");
 private final Handler worker;
 private volatile boolean closed;
 private CameraDevice device;
 private CameraCaptureSession session;
 private ImageReader reader;
 private byte[] back=new byte[320*240*2],front=new byte[320*240*2];
 private boolean ready;
 private long last;
 int delivered;

 PixCamera(ColorGame g){
  game=g;
  thread.start();
  worker=new Handler(thread.getLooper());
  worker.post(this::open);
 }

 private void fail(){
  game.runOnUiThread(()->{
   if(game.camera!=this||closed)return;
   game.stopCamera();
   Toast.makeText(game,"Camera unavailable. Close other camera apps and try again.",Toast.LENGTH_LONG).show();
  });
 }

 @SuppressLint("MissingPermission")
 private void open(){
  if(closed)return;
  try{
   CameraManager manager=(CameraManager)game.getSystemService(Context.CAMERA_SERVICE);
   String chosen=null;
   int rotation=0;
   Size size=null;
   for(String id:manager.getCameraIdList()){
    CameraCharacteristics info=manager.getCameraCharacteristics(id);
    Integer face=info.get(CameraCharacteristics.LENS_FACING);
    if(face==null||face!=CameraCharacteristics.LENS_FACING_BACK)continue;
    StreamConfigurationMap config=info.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP);
    Size[] sizes=config==null?null:config.getOutputSizes(ImageFormat.YUV_420_888);
    if(sizes==null)continue;
    long best=Long.MAX_VALUE;
    for(Size test:sizes){
     int w=test.getWidth(),h=test.getHeight();
     if(w<320||h<240)continue;
     long score=Math.abs(w-640)+Math.abs(h-480)+Math.abs(3L*w-4L*h);
     if(score<best){size=test;best=score;}
    }
    if(size!=null){
     chosen=id;
     Integer angle=info.get(CameraCharacteristics.SENSOR_ORIENTATION);
     rotation=((angle==null?90:angle)-90*game.getWindowManager().getDefaultDisplay().getRotation()+360)%360;
     break;
    }
   }
   if(size==null||chosen==null){fail();return;}
   final int angle=rotation;
   reader=ImageReader.newInstance(size.getWidth(),size.getHeight(),ImageFormat.YUV_420_888,3);
   reader.setOnImageAvailableListener(r->receive(r,angle),worker);
   manager.openCamera(chosen,new CameraDevice.StateCallback(){
    public void onOpened(CameraDevice d){
     if(closed){d.close();return;}
     device=d;
     try{
      d.createCaptureSession(Collections.singletonList(reader.getSurface()),new CameraCaptureSession.StateCallback(){
       public void onConfigured(CameraCaptureSession s){
        if(closed){s.close();return;}
        session=s;
        try{
         CaptureRequest.Builder req=d.createCaptureRequest(CameraDevice.TEMPLATE_PREVIEW);
         req.addTarget(reader.getSurface());
         s.setRepeatingRequest(req.build(),null,worker);
        }catch(Exception e){fail();}
       }
       public void onConfigureFailed(CameraCaptureSession s){s.close();fail();}
      },worker);
     }catch(Exception e){fail();}
    }
    public void onError(CameraDevice d,int code){d.close();fail();}
    public void onDisconnected(CameraDevice d){d.close();fail();}
   },worker);
  }catch(Exception e){fail();}
 }

 private void receive(ImageReader r,int angle){
  if(closed)return;
  try(Image image=r.acquireLatestImage()){
   long now=SystemClock.elapsedRealtime();
   if(image==null||now-last<48)return;
   last=now;
   Image.Plane[] p=image.getPlanes();
   ByteBuffer y=p[0].getBuffer(),u=p[1].getBuffer(),v=p[2].getBuffer();
   int ys=p[0].getRowStride(),us=p[1].getRowStride(),vs=p[2].getRowStride();
   int yp=p[0].getPixelStride(),up=p[1].getPixelStride(),vp=p[2].getPixelStride();
   int w=image.getWidth(),h=image.getHeight();
   boolean sideways=angle==90||angle==270;
   int width=sideways?h:w,height=sideways?w:h;
   int scale=Math.min(width/4,height/3);
   int x0=(width-4*scale)/2,y0=(height-3*scale)/2;
   int i=0;
   for(int row=0;row<240;row++){
    int b=y0+(2*row+1)*scale/160;
    for(int col=0;col<320;col++){
     int a=x0+(2*col+1)*scale/160;
     int sx=angle==90?b:angle==270?w-1-b:angle==180?w-1-a:a;
     int sy=angle==90?h-1-a:angle==270?a:angle==180?h-1-b:b;
     back[i++]=y.get(y.position()+sy*ys+sx*yp);
     if((col&1)==0){
      back[i++]=u.get(u.position()+(sy/2)*us+(sx/2)*up);
      back[i+1]=v.get(v.position()+(sy/2)*vs+(sx/2)*vp);
     }else i++;
    }
   }
   synchronized(this){byte[] tmp=front;front=back;back=tmp;ready=true;}
  }catch(RuntimeException e){if(!closed)fail();}
 }

 synchronized boolean publish(){
  if(!ready||closed)return false;
  ColorGame.sensor(front);
  ready=false;delivered++;
  return true;
 }

 void close(){
  if(closed)return;
  closed=true;
  ColorGame.sensor(null);
  worker.post(()->{
   if(session!=null)session.close();
   if(device!=null)device.close();
   if(reader!=null)reader.close();
   thread.quitSafely();
  });
 }
}
