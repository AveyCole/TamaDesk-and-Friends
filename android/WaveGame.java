package org.pocketv3;
import android.graphics.Bitmap;
import android.view.View;

public final class WaveGame extends StandaloneGame {
 final WaveCore core=new WaveCore();
 final Bitmap lcd=Bitmap.createBitmap(128,128,Bitmap.Config.ARGB_8888);
 final int[] screen=new int[16384];
 boolean accepts(int id){return id==57;}
 String title(){return "Pix Wave 1";}
 String controls(){return "Tap A, B or C briefly. No camera or sound yet.";}
 int startCore(byte[] rom){return core.start(rom)?1:0;}
 boolean restore(byte[] state){return core.restore(state);}
 byte[] snapshot(){return core.snapshot();}
 void audio(){}
 View makeShell(){return new ColorShell(this);}
 int advance(int ms,int keys){
  int result=core.play(ms,keys,screen);
  lcd.setPixels(screen,0,128,0,0,128,128);
  return result;
 }
 @Override protected void onDestroy(){core.close();super.onDestroy();}
}
