package org.pocketv3;
import android.widget.LinearLayout;

final class Features {
 static void permission(Library a,int request,int[] grants){Alerts.permission(a,request,grants);}
 static void launch(Library a){
  if("org.pocketv3.OPEN_FRIENDS".equals(a.getIntent().getAction())){
   a.getIntent().setAction(null);Friends.open(a);
  }
 }
 static void friends(Library a,Pastel ui,LinearLayout actions){
  ui.split(actions,ui.choice("Friends",Pastel.lilac,()->Friends.open(a)),-2);
 }
 static void sync(Library a,Pastel ui){
  ui.add(a.list,ui.choice("Pi sync   •   Link devices and saves",Pastel.pink,()->{if(!a.busy)new PiSync(a);}),-2,6);
 }
}
