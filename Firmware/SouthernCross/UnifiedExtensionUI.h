#pragma once
// The program line describes RAM context, not the selected demonstration.
static void drawExtensionProgram(const View &v) {
    char line[80], fitted[54];
    if(v.contextSize)snprintf(line,sizeof(line),"%s %s%s",tr("RAM :","RAM:"),v.context,v.contextChanged?" *":"");
    else snprintf(line,sizeof(line),"%s",tr("Aucun programme RAM identifie","No identified RAM program"));
    fitCaption(line,50,fitted,sizeof(fitted));
    lcd.fillRoundRect(4,24,312,17,3,panelColor);
    leftText(8,29,fitted,v.contextSize?white:muted);
}
static void drawExtensionActions(const View &v) {
    lcd.fillRect(0,207,320,33,bg);
    if(extensionActionNotice[0] && (page==EXT_MATRIX||page==EXT_RELAYS||page==EXT_ALED||page==EXT_LCD)){
        char msg[54];fitCaption(extensionActionNotice,page==EXT_LCD?33:51,msg,sizeof(msg));
        lcd.fillRect(4,197,page==EXT_LCD?212:312,9,bg);leftText(7,197,msg,yellow);
    }
    const bool saved=drawerHideFooter;drawerHideFooter=false;
    // These are actual visible controls, never captured again by the drawer.
    const bool capture=drawerCapture;drawerCapture=false;
    const bool armed=extensionLoadArmed==page && extensionLoadRevision==debugRevision;
    const char *load=extensionHasDemo(page)?(armed?tr("REMPLACER RAM ?","REPLACE RAM?"):tr("CHARGER","LOAD")):
        page==EXT_EPROM?tr("TEST ISOLE","TEST ONLY"):page==EXT_BP?tr("CONFIGURER","SETUP"):tr("EXEMPLES","EXAMPLES");
    button(3,209,101,28,load,armed?red:blue);
    button(109,209,101,28,v.run?tr("ARRETER","STOP"):tr("EXECUTER","RUN"),v.run?red:green);
    button(215,209,102,28,tr("DEBOGUER","DEBUG"),blue);
    drawerCapture=capture;drawerHideFooter=saved;
}

static void drawExtensionInput() {
    label(160,13,tr("Clavier Z80 - entree 86h","Z80 keypad - input 86h"),1,white);
    for(int k=0;k<16;++k)button(5+(k%4)*78,31+(k/4)*41,75,38,keyName(k),keyGreen,2,TFT_BLACK);
    button(5,207,310,30,tr("Retour au peripherique","Back to peripheral"),green);
}
