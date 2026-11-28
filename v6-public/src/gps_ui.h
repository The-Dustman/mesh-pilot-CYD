#pragma once
// GPS commands are local companion requests. Channel transmissions require a
// touchscreen opt-in each boot; reconnect never replays old coordinates.
gps_tools::Fix gpsFix;
gps_tools::Breadcrumb breadcrumb;
bool gpsUse=true,gpsKnown=false,gpsPresent=false,gpsRadioOn=false;
gps_channels::Mode breadcrumbMode,wardriveMode;
bool& breadcrumbOn=breadcrumbMode.enabled;
bool& wardriveOn=wardriveMode.enabled;
bool gpsLogFailed=false,gpsClockSeen=false;
bool gpsDiagKnown=false,gpsDiagSupported=false,gpsDiagValid=false;
uint32_t gpsDiagAt=0,gpsFixAge=0;
uint32_t gpsPollAt=0,gpsVarsAt=0,gpsClockAt=0,gpsPaintAt=0,wardriveAt=0;
bool wardriveSent=false;
int gpsSetting=-1;
uint32_t wardrivePeriod=120000;
String gpsInfo="Read radio GPS; location age is radio-reported.";
bool gpsPickingTrail=true;int gpsChannelPage=0;
bool gpsCheckingTrail=true;uint8_t gpsCheckingSlot=gps_channels::UNASSIGNED;
void drawGpsChannels(bool trail);
gps_channels::Mode& gpsMode(bool trail){return trail?breadcrumbMode:wardriveMode;}
const char* gpsPreference(bool trail){return trail?"gpsBcDest":"gpsWdDest";}
gps_channels::View gpsChannelView(int slot,uint8_t fingerprint[32]){
  if(!ready||!linkActive||!haveSelfKey||slot<0||slot>=maxChannels||!haveChannelKey[slot]||!channels[slot].length()||channels[slot].length()>32)return {};
  if(mbedtls_sha256_ret(channelKeys[slot],16,fingerprint,0)!=0)return {};
  return gps_channels::View(slot,channels[slot].c_str(),selfPublicKey,fingerprint,true);
}
bool gpsSelectionMatches(bool trail){uint8_t fingerprint[32];auto& mode=gpsMode(trail);return mode.selected.matches(gpsChannelView(mode.selected.slot,fingerprint));}
String gpsSelectedName(bool trail){auto& selected=gpsMode(trail).selected;return selected.assigned()?displayText(String(selected.name)):String("Unassigned");}
void gpsLoadChannel(bool trail){
  uint8_t saved[gps_channels::WIRE_SIZE];auto& mode=gpsMode(trail);mode=gps_channels::Mode{};
  if(prefs.getBytesLength(gpsPreference(trail))==sizeof(saved)&&prefs.getBytes(gpsPreference(trail),saved,sizeof(saved))==sizeof(saved))mode.restore(saved,sizeof(saved));
}
bool gpsSelectChannel(bool trail,int slot){
  auto& mode=gpsMode(trail);mode.disable();if(trail)breadcrumb.reset();else wardriveSent=false;
  gps_channels::Selection choice;
  if(slot>=0){uint8_t fingerprint[32];if(!choice.choose(gpsChannelView(slot,fingerprint))){gpsInfo="Channel unavailable; reconnect and select again.";return false;}}
  uint8_t saved[gps_channels::WIRE_SIZE],readback[gps_channels::WIRE_SIZE];
  if(!gps_channels::encode(choice,saved,sizeof(saved))||prefs.putBytes(gpsPreference(trail),saved,sizeof(saved))!=sizeof(saved)
    ||prefs.getBytes(gpsPreference(trail),readback,sizeof(readback))!=sizeof(readback)||memcmp(saved,readback,sizeof(saved))||!mode.restore(readback,sizeof(readback))){
    gpsInfo="Channel choice not saved; sharing remains off.";return false;
  }
  gpsInfo=slot<0?"Destination unassigned; sharing remains off.":"Destination saved; enable sharing when ready.";return true;
}
void resetGpsLink(){breadcrumbMode.disable();wardriveMode.disable();breadcrumb.reset();wardriveSent=false;gpsFix.valid=false;gpsKnown=false;gpsPresent=false;gpsRadioOn=false;gpsClockSeen=false;gpsSetting=-1;gpsVarsAt=millis()-60000;gpsPollAt=millis()-5000;gpsDiagKnown=false;gpsDiagSupported=false;gpsDiagValid=false;gpsDiagAt=millis()-5000;}
bool gpsUsable(){return gps_tools::fresh(gpsFix,millis())&&(firmwareCode<14||gpsDiagKnown)&&(!gpsDiagSupported||(gpsDiagValid&&uint32_t(millis()-gpsDiagAt)<=15000&&gpsFixAge+uint32_t(millis()-gpsDiagAt)<=15000));}
void initGps(){gpsLoadChannel(true);gpsLoadChannel(false);gpsUse=prefs.getBool("gpsUse",true);wardrivePeriod=prefs.getULong("gpsRate",120000);if(wardrivePeriod!=60000&&wardrivePeriod!=120000&&wardrivePeriod!=300000)wardrivePeriod=120000;resetGpsLink();}
void gpsStop(){breadcrumbOn=wardriveOn=false;breadcrumb.reset();wardriveSent=false;gpsInfo="Sharing stopped. Already-sent reports stay sent.";}
bool gpsModeStart(bool trail){
  if(!ready||!linkActive){gpsInfo="Connect the radio and load channels first.";return false;}
  if(!storageReady||gpsLogFailed){gpsInfo="Check storage and clear/export GPS log first.";return false;}
  auto& mode=gpsMode(trail);uint8_t fingerprint[32];
  if(!mode.enable(gpsChannelView(mode.selected.slot,fingerprint))){gpsInfo="Choose a valid destination channel first.";return false;}
  gpsUse=true;prefs.putBool("gpsUse",true);gpsSetting=1;
  if(trail)breadcrumb.reset();else wardriveSent=false;
  gpsInfo="Sharing enabled; waiting for radio GPS and clock.";return true;
}
void gpsLog(const char* kind,uint32_t timestamp,const String& text){
  if(fixtureMode)return;
  if(!storageReady){gpsLogFailed=true;gpsStop();gpsInfo="Storage unavailable; sharing stopped.";return;}
  File check=LittleFS.open("/gps-reports.csv","r");size_t size=check?check.size():0;if(check)check.close();
  if(size>=524288){gpsLogFailed=true;gpsStop();gpsInfo="GPS log full; sharing stopped. Export logs first.";return;}
  File f=LittleFS.open("/gps-reports.csv","a");
  if(!f){gpsLogFailed=true;gpsStop();gpsInfo="GPS log unavailable; sharing stopped.";return;}
  char row[220];int n=snprintf(row,sizeof(row),"%lu,%s,%.6f,%.6f,radio,unknown,%s\n",(unsigned long)timestamp,kind,gpsFix.lat,gpsFix.lon,text.c_str());
  bool ok=n>0&&n<int(sizeof(row))&&f.write(reinterpret_cast<const uint8_t*>(row),n)==size_t(n);f.flush();f.close();
  if(!ok){gpsLogFailed=true;gpsStop();gpsInfo="GPS log write failed; sharing stopped.";}
}
bool gpsSend(bool trail){
  auto& mode=gpsMode(trail);uint8_t fingerprint[32];int slot=mode.selected.slot;
  if(!mode.guard(gpsChannelView(slot,fingerprint))){gpsInfo="Destination unavailable or changed; select again.";return false;}
  const char* name=mode.selected.name;
  uint32_t stamp=max(nowSeconds(),lastOutgoingTimestamp+1);
  char text[121];int n=snprintf(text,sizeof(text),"%s t=%lu geo:%.6f,%.6f radio_pos fix_age=unknown",trail?"BREADCRUMB":"WARDRIVE",(unsigned long)nowSeconds(),gpsFix.lat,gpsFix.lon);
  if(n<0||n>=int(sizeof(text)))return false;
  bool available=false;for(int i=0;i<4;i++)if(!sends[i].active||sends[i].done||sends[i].timedOut||sends[i].automatic)available=true;
  if(!available)return false;
  // Record intent before issuing a command; a storage error must prevent TX.
  gpsLog(trail?"breadcrumb":"wardrive",stamp,"intent");
  if(gpsLogFailed)return false;
  int watch=createSendWatch(stamp,false,slot,nullptr,name,String(text),true);if(watch<0)return false;
  sends[watch].gps=true;
  pendingSend=watch;lastOutgoingTimestamp=stamp;
  uint8_t packet[133]={3,0,uint8_t(slot)};protocol::write32(packet+3,stamp);memcpy(packet+7,text,n);
  // Consume the occurrence even on an uncertain write: do not resend it.
  if(trail)breadcrumb.dispatched(millis());else {wardriveAt=millis();wardriveSent=true;}
  if(!sendCommand(packet,n+7,Pending::SEND)){
    recordOutgoing(false);sends[watch].timedOut=true;updateSendResult(stamp,field::SendState::UNCONFIRMED);pendingSend=-1;
    gpsInfo="GPS send unconfirmed; no retry of this report.";failLink("GPS send unconfirmed; reconnect.");
  }else gpsInfo=String("Report requested on ")+name+"; see Net > Sent.";
  return true;
}
void gpsRequestSend(bool trail){
  auto& mode=gpsMode(trail);uint8_t fingerprint[32];
  if(!mode.guard(gpsChannelView(mode.selected.slot,fingerprint))){gpsInfo="Destination unavailable or changed; select again.";return;}
  gpsCheckingTrail=trail;gpsCheckingSlot=mode.selected.slot;
  uint8_t query[]={31,gpsCheckingSlot};
  if(!sendCommand(query,sizeof(query),Pending::GPS_CHANNEL_CHECK)){mode.disable();gpsInfo="Channel check failed; sharing stopped.";}
}
void gpsApplyClock(uint32_t value){
  if(value<1577836800u||value>4102444799u){gpsInfo="Radio UTC not valid yet; sharing paused.";gpsClockSeen=false;return;}
  clockBase=value;clockAt=millis();clockTrusted=true;clockWriteWanted=false;clockSource="Radio clock / GPS on radio";
  struct timeval tv{time_t(value),0};settimeofday(&tv,nullptr);gpsClockSeen=true;
  // The normal clock checkpoint persists time once a minute, not every poll.
}
bool handleGpsReply(const Reply& r){
  Pending job=pending;
  if(job!=Pending::GPS_VARS&&job!=Pending::GPS_SETTING&&job!=Pending::GPS_TELEM&&job!=Pending::GPS_CLOCK&&job!=Pending::GPS_DIAG&&job!=Pending::GPS_CHANNEL_CHECK)return false;
  if(job==Pending::GPS_CHANNEL_CHECK&&(r.code==1||r.code==18)){
    pending=Pending::NONE;auto& mode=gpsMode(gpsCheckingTrail);if(!mode.enabled)return true;char name[33];uint8_t key[16];
    if(r.code==1||!gps_channels::channelReply(r.data,r.length,gpsCheckingSlot,name,key)){
      mode.disable();gpsInfo="Destination missing; sharing stopped.";return true;
    }
    // Refresh from the radio's reply, not the list cached at connection time.
    channels[gpsCheckingSlot]=String(name);memcpy(channelKeys[gpsCheckingSlot],key,16);haveChannelKey[gpsCheckingSlot]=true;
    uint8_t fingerprint[32];if(!mode.guard(gpsChannelView(gpsCheckingSlot,fingerprint))){gpsInfo="Destination changed; select it again to share.";return true;}
    if(gpsUse&&gpsClockSeen&&gpsUsable())gpsSend(gpsCheckingTrail);
    return true;
  }
  if(r.code==1){pending=Pending::NONE;if(job==Pending::GPS_DIAG){gpsDiagKnown=true;gpsDiagValid=false;return true;}gpsFix.valid=false;gpsInfo="Radio rejected GPS request; GPS firmware required.";if(job==Pending::GPS_VARS){gpsKnown=true;gpsPresent=false;}return true;}
  if(job==Pending::GPS_DIAG&&r.code==29){
    pending=Pending::NONE;char text[192];size_t n=min(size_t(r.length-1),sizeof(text)-1);memcpy(text,r.data+1,n);text[n]=0;
    bool previouslyValid=gpsDiagValid;gpsDiagKnown=true;bool parsed=gps_tools::diagnostic(text,gpsDiagValid,gpsFixAge);
    if(parsed)gpsDiagSupported=true;else gpsDiagValid=false;
    if(gpsDiagSupported&&!gpsDiagValid)gpsInfo="Radio reports no fresh GPS fix; sharing paused.";
    else if(gpsDiagSupported&&gpsDiagValid&&!previouslyValid)gpsInfo="Live GPS status; radio position age unknown.";
    return true;
  }
  if(job==Pending::GPS_VARS&&r.code==21){
    pending=Pending::NONE;String settings;for(size_t i=1;i<r.length;i++)settings+=char(r.data[i]);settings=","+settings+",";
    int at=settings.indexOf(",gps:");gpsKnown=true;gpsPresent=at>=0;gpsRadioOn=at>=0&&settings[at+5]=='1';
    if(!gpsPresent)gpsInfo="Radio does not expose GPS; GPS-capable firmware needed.";
    else if(!gpsRadioOn){gpsFix.valid=false;gpsInfo="Radio GPS off. Tap GPS power to enable.";}return true;
  }
  if(job==Pending::GPS_SETTING&&r.code==0){pending=Pending::NONE;gpsKnown=false;gpsVarsAt=millis()-60000;gpsInfo="GPS setting accepted; checking radio.";return true;}
  if(job==Pending::GPS_CLOCK&&r.code==9&&r.length>=5){pending=Pending::NONE;gpsApplyClock(protocol::read32(r.data+1));return true;}
  if(job==Pending::GPS_TELEM&&r.code==0x8b){
    if(r.length<8||!haveSelfKey||memcmp(r.data+2,selfPublicKey,6))return false;
    pending=Pending::NONE;gps_tools::Fix next;
    if(gps_tools::telemetry(r.data,r.length,selfPublicKey,nowSeconds(),millis(),next)){
      gpsFix=next;if(breadcrumbOn&&gpsUsable())breadcrumb.observe(gpsFix,millis());
      if(!breadcrumbOn&&!wardriveOn)gpsInfo="Radio position received; fix age unavailable.";
    }else {gpsFix.valid=false;gpsInfo="No usable radio GPS position; sharing paused.";}
    return true;
  }
  return false;
}
void drawGps(){
  screen=Screen::GPS;header("GPS / voluntary sharing");
  lcd.setTextColor(TFT_WHITE,BG);
  String position=gpsUsable()?String(gpsFix.lat,6)+", "+String(gpsFix.lon,6):"Waiting for usable radio GPS";
  lcd.drawString(position,12,43,2);lcd.drawString(clockText().substring(0,32),12,65,1);
  smallButton(12,82,142,28,gpsUse?"GPS reads on":"GPS reads off");smallButton(160,82,148,28,gpsRadioOn?"GPS power off":"GPS power on");
  smallButton(12,116,142,28,breadcrumbOn?"Stop crumbs":"Start crumbs");smallButton(160,116,148,28,wardriveOn?"Stop wardrive":"Start wardrive");
  smallButton(12,150,142,28,"Timing / channels");smallButton(160,150,148,28,"Stop all sharing");
  smallButton(12,184,92,28,"Back");smallButton(110,184,92,28,"Clock");smallButton(208,184,100,28,(String(wardrivePeriod/60000)+"m drive").c_str());
  lcd.setTextColor(TFT_ORANGE,BG);lcd.drawString(gpsInfo.substring(0,49),12,222,1);gpsPaintAt=millis();
}
bool gpsConfirmTrail=false;
void drawGpsConfirm(bool trail){
  if(!gpsSelectionMatches(trail)){gpsInfo="Select a destination; sharing remains off.";drawGpsChannels(trail);return;}
  gpsConfirmTrail=trail;screen=Screen::GPS_CONFIRM;header("Share your radio position?");lcd.setTextColor(TFT_WHITE,BG);
  lcd.drawString("Destination:",12,42,1);lcd.drawString(gpsSelectedName(trail).substring(0,32),12,57,2);
  lcd.drawString("Members can see your timestamp and position.",12,76,1);
  lcd.drawString("Radio telemetry has no GPS-fix age/status.",12,98,1);
  lcd.drawString("Reports may contain an older radio position.",12,118,1);
  lcd.drawString("Sharing stays OFF after reboot. Stop anytime.",12,144,1);
  smallButton(12,181,142,32,"Cancel");smallButton(166,181,142,32,"Enable sharing");
}
void drawGpsHelp(){
  screen=Screen::GPS_HELP;header("GPS timing / channels");smallButton(238,4,70,26,"Clear");lcd.setTextColor(TFT_WHITE,BG);
  smallButton(12,40,296,27,("Crumbs: "+gpsSelectedName(true)).substring(0,32).c_str());
  lcd.drawString("Stationary: every 30 minutes.",12,74,1);
  lcd.drawString("Move >50 ft: immediate, then every minute.",12,91,1);
  lcd.drawString("Stationary = no new 50 ft movement for 2 min.",12,108,1);
  smallButton(12,125,296,27,("Wardrive: "+gpsSelectedName(false)).substring(0,32).c_str());
  lcd.drawString("Wardrive interval: select 1 / 2 / 5 min.",12,159,1);
  lcd.drawString("Radio firmware must sync its clock from GPS.",12,176,1);
  smallButton(12,196,142,29,"Back");smallButton(166,196,142,29,"Export via USB");
}
void drawGpsChannels(bool trail){
  gpsPickingTrail=trail;screen=Screen::GPS_CHANNELS;header(trail?"Breadcrumb destination":"Wardriving destination");
  std::vector<int> slots;if(ready&&linkActive)for(int i=0;i<maxChannels;i++)if(channels[i].length()&&haveChannelKey[i])slots.push_back(i);
  gpsChannelPage=constrain(gpsChannelPage,0,max(0,int((slots.size()+3)/4)-1));
  for(int row=0;row<4;row++){int index=gpsChannelPage*4+row;if(index>=int(slots.size()))break;int slot=slots[index];
    String label=String(slot+1)+": "+displayText(channels[slot]);
    if(gpsMode(trail).selected.slot==slot&&gpsSelectionMatches(trail))label="* "+label;
    smallButton(12,42+row*32,296,28,label.substring(0,32).c_str());
  }
  if(slots.empty()){lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("Connect a radio with named channels first.",12,60,1);}
  smallButton(12,177,64,28,"Prev");smallButton(82,177,64,28,"Next");smallButton(152,177,70,28,"Clear");smallButton(228,177,80,28,"Back");
  lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("Existing channels; selection leaves sharing off.",12,219,1);
}
void gpsExport(){
  Serial.println("GPS_CSV_BEGIN");Serial.println("timestamp,kind,latitude,longitude,source,fix_age,dispatch");
  File f=LittleFS.open("/gps-reports.csv","r");if(f){uint8_t buf[256];while(f.available()){size_t n=f.read(buf,sizeof(buf));Serial.write(buf,n);}f.close();}
  Serial.println("GPS_CSV_END");
}
bool gpsTouch(int x,int y){
  if(screen==Screen::GPS_CHANNELS){
    if(y>=42&&y<170&&(y-42)%32<28&&x>=12&&x<=308){
      std::vector<int> slots;if(ready&&linkActive)for(int i=0;i<maxChannels;i++)if(channels[i].length()&&haveChannelKey[i])slots.push_back(i);
      int index=gpsChannelPage*4+(y-42)/32;if(index<int(slots.size())){gpsSelectChannel(gpsPickingTrail,slots[index]);drawGpsHelp();}
    }else if(y>=177&&y<=205){if(x>=12&&x<=76){gpsChannelPage--;drawGpsChannels(gpsPickingTrail);}else if(x>=82&&x<=146){gpsChannelPage++;drawGpsChannels(gpsPickingTrail);}
      else if(x>=152&&x<=222){gpsSelectChannel(gpsPickingTrail,-1);drawGpsHelp();}else if(x>=228&&x<=308)drawGpsHelp();}return true;
  }
  if(screen==Screen::GPS_CLEAR){if(y>=181&&y<=213){
    if(x>=166&&x<=308){gpsStop();bool ok=!LittleFS.exists("/gps-reports.csv")||LittleFS.remove("/gps-reports.csv");gpsLogFailed=!ok;gpsInfo=ok?"GPS reports cleared; sharing stopped.":"Could not clear GPS reports.";}
    drawGps();}return true;}
  if(screen==Screen::GPS_CONFIRM){if(y>=181&&y<=213){if(x>=166&&x<=308)gpsModeStart(gpsConfirmTrail);drawGps();}return true;}
  if(screen==Screen::GPS_HELP){
    if(x>=12&&x<=308&&y>=40&&y<=67){gpsChannelPage=0;drawGpsChannels(true);return true;}
    if(x>=12&&x<=308&&y>=125&&y<=152){gpsChannelPage=0;drawGpsChannels(false);return true;}
    if(x>=238&&x<=308&&y>=4&&y<=30){screen=Screen::GPS_CLEAR;header("Delete saved GPS reports?");lcd.setTextColor(TFT_WHITE,BG);lcd.drawString("Export via USB first if you want to keep them.",12,60,1);lcd.drawString("This stops both sharing modes.",12,90,1);smallButton(12,181,142,32,"Cancel");smallButton(166,181,142,32,"Clear reports");return true;}
    if(y>=196&&y<=225){if(x>=166&&x<=308){gpsExport();gpsInfo="CSV printed to USB serial (115200 baud).";}drawGps();}return true;}
  if(screen!=Screen::GPS)return false;
  if(y>=82&&y<=110){
    if(x>=12&&x<=154){gpsUse=!gpsUse;prefs.putBool("gpsUse",gpsUse);if(!gpsUse){gpsStop();gpsFix.valid=false;}else resetGpsLink();}
    else if(x>=160&&x<=308){if(ready){gpsSetting=gpsRadioOn?0:1;gpsUse=true;prefs.putBool("gpsUse",true);if(gpsRadioOn)gpsStop();}else gpsInfo="Connect radio first.";}
  }else if(y>=116&&y<=144){
    if(x>=12&&x<=154){if(breadcrumbOn){breadcrumbOn=false;breadcrumb.reset();gpsInfo="Breadcrumb sharing stopped.";}else {drawGpsConfirm(true);return true;}}
    else if(x>=160&&x<=308){if(wardriveOn){wardriveOn=false;gpsInfo="Wardriving stopped.";}else {drawGpsConfirm(false);return true;}}
  }else if(y>=150&&y<=178){if(x>=12&&x<=154){drawGpsHelp();return true;}else if(x>=160&&x<=308)gpsStop();}
  else if(y>=184&&y<=212){if(x>=12&&x<=104){drawSettings();return true;}else if(x>=110&&x<=202){clockDigits="";drawClock();return true;}
    else if(x>=208&&x<=308){wardrivePeriod=wardrivePeriod==60000?120000:wardrivePeriod==120000?300000:60000;prefs.putULong("gpsRate",wardrivePeriod);}}
  drawGps();return true;
}
void tickGps(){
  if(fixtureMode)return;
  if(screen==Screen::GPS&&millis()-gpsPaintAt>=1000)drawGps();
  if(!gpsUse||!ready||!linkActive)return;
  if(breadcrumbOn&&!gpsSelectionMatches(true)){breadcrumbMode.disable();breadcrumb.reset();gpsInfo="Breadcrumb destination changed; sharing stopped.";}
  if(wardriveOn&&!gpsSelectionMatches(false)){wardriveMode.disable();wardriveSent=false;gpsInfo="Wardrive destination changed; sharing stopped.";}
  if(breadcrumbOn&&gpsUsable())breadcrumb.observe(gpsFix,millis());
  if(pending!=Pending::NONE||networkAction!=NetworkAction::NONE||remoteWaiting||nearby.active||antennaBatch||antennaSampleActive||manageAction!=ManageAction::NONE)return;
  if(gpsSetting>=0){uint8_t q[]={41,'g','p','s',':',uint8_t(gpsSetting?'1':'0')};gpsSetting=-1;sendCommand(q,sizeof(q),Pending::GPS_SETTING);return;}
  if(!gpsKnown||millis()-gpsVarsAt>=60000){gpsVarsAt=millis();uint8_t q=40;sendCommand(&q,1,Pending::GPS_VARS);return;}
  if(!gpsPresent||!gpsRadioOn)return;
  if(firmwareCode>=14&&(!gpsDiagKnown||millis()-gpsDiagAt>=5000)){gpsDiagAt=millis();uint8_t q[]={66,'g','p','s',' ','d','i','a','g'};sendCommand(q,sizeof(q),Pending::GPS_DIAG);return;}
  if(gpsUsable()&&(!gpsClockSeen||millis()-gpsClockAt>=60000)){gpsClockAt=millis();uint8_t q=5;sendCommand(&q,1,Pending::GPS_CLOCK);return;}
  if(gpsClockSeen&&gpsUsable()){
    if(breadcrumbOn&&breadcrumb.due(millis())){gpsRequestSend(true);return;}
    if(wardriveOn&&(!wardriveSent||millis()-wardriveAt>=wardrivePeriod)){gpsRequestSend(false);return;}
  }
  if(millis()-gpsPollAt>=5000){gpsPollAt=millis();uint8_t q[]={39,0,0,0};sendCommand(q,sizeof(q),Pending::GPS_TELEM);}
}
