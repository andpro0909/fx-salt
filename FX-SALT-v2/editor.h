// FX-SALT - interfaz
namespace ui {
const Colour bg(0xff0b0e14), card(0xff171d27), line(0xff2d3747), ink(0xffeef3f8), dim(0xff94a3b5),
             screen(0xff111b26), screen2(0xff1b2937), sdim(0xff8fa3b5), teal(0xff0fa893), mint(0xff48eed0),
             coral(0xffe5604a), violet(0xff6f5ce6), amber(0xffd98a12), cream(0xff2b231d);
inline String tr(const char* s){ return String::fromUTF8(s); }
inline Font font(float h,bool bold=false){ return Font(h,bold?Font::bold:Font::plain); }
inline void set(AudioProcessorValueTreeState& s,P id,float v){ auto* q=s.getParameter(defs[id].id); q->setValueNotifyingHost(q->convertTo0to1(v)); }
inline void gesture(AudioProcessorValueTreeState& s,P id,bool begin){ auto* q=s.getParameter(defs[id].id); if(begin) q->beginChangeGesture(); else q->endChangeGesture(); }
}

struct Look : LookAndFeel_V4 {
    Look(){ using namespace ui;
        setColour(ComboBox::textColourId,ink); setColour(ComboBox::backgroundColourId,card); setColour(ComboBox::outlineColourId,line);
        setColour(ComboBox::arrowColourId,dim);
        setColour(PopupMenu::backgroundColourId,card); setColour(PopupMenu::textColourId,ink);
        setColour(PopupMenu::highlightedBackgroundColourId,teal); setColour(PopupMenu::highlightedTextColourId,Colours::white);
        setColour(TextButton::buttonColourId,card); setColour(TextButton::textColourOffId,ink);
        setColour(Slider::textBoxOutlineColourId,Colours::transparentBlack);
        setColour(TextEditor::backgroundColourId,card); setColour(TextEditor::textColourId,ink);
        setColour(TextEditor::outlineColourId,line); setColour(TextEditor::focusedOutlineColourId,teal);
        setColour(CaretComponent::caretColourId,ink); setColour(Label::textColourId,dim); }
    Font getComboBoxFont(ComboBox&) override { return ui::font(14); }
    Font getPopupMenuFont() override { return ui::font(15); }
    Font getTextButtonFont(TextButton&,int) override { return ui::font(14,true); }

    // skin: 0 claro, 1 pantalla oscura, 2 rueda de equipo analogico
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float a0,float a1,Slider& s) override {
        int skin=s.getProperties()["skin"]; bool inverse=s.getProperties()["inverse"];
        auto c=Rectangle<float>((float)x,(float)y,(float)w,(float)h).getCentre();
        float r=jmin(w,h)*0.5f-3, a=a0+pos*(a1-a0);
        auto col=s.findColour(Slider::rotarySliderFillColourId);
        auto arc=[&](float rad,float from,float to,float th,Colour colour){ Path p; p.addCentredArc(c.x,c.y,rad,rad,0,from,to,true);
            g.setColour(colour); g.strokePath(p,PathStrokeType(th,PathStrokeType::curved,PathStrokeType::rounded)); };
        auto disc=[&](float rad,Colour top,Colour bottom){ g.setGradientFill(ColourGradient(top,c.x,c.y-rad,bottom,c.x,c.y+rad,false));
            g.fillEllipse(c.x-rad,c.y-rad,2*rad,2*rad); };
        auto pointer=[&](float from,float to,float th,Colour colour){ g.setColour(colour);
            g.drawLine(c.x+std::sin(a)*from,c.y-std::cos(a)*from,c.x+std::sin(a)*to,c.y-std::cos(a)*to,th); };
        if(skin==2){ // baquelita con aro de aluminio y marcas
            for(int i=0;i<=10;i++){ float t=a0+(a1-a0)*i/10; g.setColour(ui::ink.withAlpha(0.6f));
                g.drawLine(c.x+std::sin(t)*(r-4),c.y-std::cos(t)*(r-4),c.x+std::sin(t)*r,c.y-std::cos(t)*r,1.3f); }
            float k=r-7; g.setColour(Colours::black.withAlpha(0.22f)); g.fillEllipse(c.x-k,c.y-k+3,2*k,2*k);
            disc(k,Colour(0xfffdfdfd),Colour(0xff8d969c)); disc(k*0.78f,Colour(0xff3a4149),Colour(0xff0e1216));
            pointer(k*0.2f,k*0.76f,3.2f,Colours::white); return; }
        bool dark=skin==1; float th=jmax(3.f,r*0.11f);
        float from=a0; if(s.getMinimum()<0 && s.getMaximum()>0) from=a0+(float)s.valueToProportionOfLength(0.0)*(a1-a0);
        if(inverse) from=a0;
        arc(r,a0,a1,th,dark?Colour(0xff31445a):ui::line);
        arc(r,jmin(from,a),jmax(from,a),th*2.4f,col.withAlpha(0.22f)); arc(r,jmin(from,a),jmax(from,a),th,col);
        float k=r-th-3;
        g.setColour(Colours::black.withAlpha(dark?0.4f:0.14f)); g.fillEllipse(c.x-k,c.y-k+3,2*k,2*k);
        if(dark) disc(k,Colour(0xff3d5066),Colour(0xff17222f)); else disc(k,Colour(0xff55637a),Colour(0xff171e29));
        pointer(k*0.45f,k*0.86f,jmax(2.4f,k*0.11f),dark?Colours::white:ui::ink); }

    void drawToggleButton(Graphics& g,ToggleButton& b,bool,bool) override {
        auto r=b.getLocalBounds().toFloat().withSizeKeepingCentre(30,16); bool on=b.getToggleState();
        g.setColour(on?b.findColour(ToggleButton::tickColourId):Colour(0xff9aa7b1)); g.fillRoundedRectangle(r,8);
        g.setColour(Colours::white); g.fillEllipse(on?r.getRight()-14:r.getX()+2,r.getY()+2,12,12);
        if(b.hasKeyboardFocus(false)){ g.setColour(ui::teal); g.drawRoundedRectangle(r.expanded(2),10,1.2f); } }
};

// selector de 2-3 opciones ligado a un parametro
struct Seg : Component {
    StringArray items; Colour col; int value=0; std::unique_ptr<ParameterAttachment> at;
    Seg(AudioProcessorValueTreeState& s,P id,StringArray n,Colour c):items(n),col(c){
        at=std::make_unique<ParameterAttachment>(*s.getParameter(defs[id].id),[this](float v){ value=roundToInt(v); repaint(); });
        at->sendInitialUpdate(); setMouseCursor(MouseCursor::PointingHandCursor); }
    void paint(Graphics& g) override { float w=getWidth()/(float)items.size(), h=(float)getHeight();
        g.setColour(Colour(0xff0f141c)); g.fillRoundedRectangle(getLocalBounds().toFloat(),h/2);
        for(int i=0;i<items.size();i++){ Rectangle<float> r(i*w,0,w,h);
            if(i==value){ g.setColour(col); g.fillRoundedRectangle(r.reduced(1.5f),h/2-1.5f); }
            g.setColour(i==value?Colours::white:ui::ink); g.setFont(ui::font(12,true)); g.drawText(items[i],r,Justification::centred); } }
    void mouseDown(const MouseEvent& e) override { at->setValueAsCompleteGesture((float)jlimit(0,items.size()-1,e.x*items.size()/jmax(1,getWidth()))); }
};

// teclado de una octava: encendida = el afinador puede ir a esa nota
struct Keys : Component {
    Proc& proc; int sung=-1;
    Keys(Proc& p):proc(p){ setMouseCursor(MouseCursor::PointingHandCursor); }
    Rectangle<float> keyRect(int pc) const { static const int white[]={0,-1,1,-1,2,3,-1,4,-1,5,-1,6}; static const float black[]={0,1,0,2,0,0,4,0,5,0,6,0};
        float w=getWidth()/7.f, h=(float)getHeight();
        if(white[pc]>=0) return {white[pc]*w+1,0,w-2,h};
        return {black[pc]*w-w*0.3f,0,w*0.6f,h*0.6f}; }
    static bool isBlack(int pc){ return pc==1||pc==3||pc==6||pc==8||pc==10; }
    void paint(Graphics& g) override {
        static const char* names[]={"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
        float p[NUM]={}; for(int i=0;i<NUM;i++) p[i]=proc.get((P)i);
        for(int pass=0;pass<2;pass++) for(int pc=0;pc<12;pc++){ if(isBlack(pc)!=(pass==1)) continue;
            auto r=keyRect(pc); bool on=Chain::allowed(p,pc), now=pc==sung, bk=isBlack(pc);
            Colour c=now?ui::mint:on?(bk?Colour(0xff157f71):Colour(0xffd4f4ee)):(bk?Colour(0xff25303b):Colour(0xff8793a0));
            g.setColour(c); g.fillRoundedRectangle(r,4); g.setColour(ui::screen); g.drawRoundedRectangle(r,4,1.5f);
            g.setColour(now?ui::screen:bk?Colours::white:ui::screen); g.setFont(ui::font(bk?10.f:12.f,true));
            g.drawText(names[pc],r.withTrimmedTop(r.getHeight()-18),Justification::centred); } }
    void mouseDown(const MouseEvent& e) override {
        float p[NUM]={}; for(int i=0;i<NUM;i++) p[i]=proc.get((P)i);
        int hit=-1; for(int pass=0;pass<2&&hit<0;pass++) for(int pc=0;pc<12;pc++)
            if(isBlack(pc)==(pass==0) && keyRect(pc).contains(e.position)){ hit=pc; break; }
        if(hit>=0){ proc.set((P)(NOTE0+hit),Chain::allowed(p,hit)?2.f:1.f); repaint(); } }
};

// ecualizador de puntos arrastrables con analizador
struct EqGraph : Component {
    struct Band { const char* name; P f,g,q,on; int type; uint32 col; }; // g/q = NUM si no tiene
    static const int N=7, FFT=2048;
    static const Band* bands(){ static const Band b[N]={
        {"Corte",LOWCUT,NUM,NUM,EQ1_ON,0,0xffff6b6b},{"Cuerpo",FBODY,BODY,NUM,EQ2_ON,3,0xffffa94d},{"Barro",FMUD,MUD,QMUD,EQ1_ON,1,0xffffe066},
        {"Medios",FMID,MID,QMID,EQ2_ON,1,0xff69db7c},{"Presencia",FPRES,PRES,QPRES,EQ1_ON,1,0xff48eed0},{"Brillo",FBRI,BRIGHT,NUM,BRI_ON,2,0xff74c0fc},
        {"Aire",FAIR,AIR,NUM,EQ2_ON,2,0xffc59bff}}; return b; }
    Proc& proc; int sel=4, drag=-1; float spec[FFT/2]={};
    EqGraph(Proc& p):proc(p){ std::fill(std::begin(spec),std::end(spec),-100.f); setMouseCursor(MouseCursor::CrosshairCursor); }

    float plotH() const { return getHeight()-22.f; }
    float xOf(double hz) const { return (float)(std::log(hz/20)/std::log(1000.0))*getWidth(); }
    double hzAt(float x) const { return 20*std::pow(1000.0,jlimit(0.f,1.f,x/getWidth())); }
    float yOf(float db) const { return plotH()*0.5f-db/15.f*plotH()*0.5f; }
    Point<float> node(int i) const { auto& b=bands()[i]; return {xOf(proc.get(b.f)),yOf(b.g==NUM?0:proc.get(b.g))}; }

    void analyse(){ // FFT propia, sin modulos extra
        static float re[FFT],im[FFT]; int w=proc.scopePos.load();
        for(int i=0;i<FFT;i++){ re[i]=proc.scope[(size_t)((w+i)%Proc::SCOPE)]*(0.5f-0.5f*std::cos(6.2831853f*i/(FFT-1))); im[i]=0; }
        for(int i=1,j=0;i<FFT;i++){ int bit=FFT>>1; for(;j&bit;bit>>=1) j^=bit; j^=bit; if(i<j) std::swap(re[i],re[j]); }
        for(int len=2;len<=FFT;len<<=1){ float ang=-6.2831853f/len;
            for(int i=0;i<FFT;i+=len) for(int k=0;k<len/2;k++){ float c=std::cos(ang*k), s=std::sin(ang*k); int u=i+k, v=u+len/2;
                float tr_=re[v]*c-im[v]*s, ti=re[v]*s+im[v]*c; re[v]=re[u]-tr_; im[v]=im[u]-ti; re[u]+=tr_; im[u]+=ti; } }
        for(int i=0;i<FFT/2;i++){ float db=Decibels::gainToDecibels(std::sqrt(re[i]*re[i]+im[i]*im[i])*4/FFT,-100.f);
            spec[i]=db>spec[i]?db:spec[i]+(db-spec[i])*0.25f; } }

    void paint(Graphics& g) override {
        float W=(float)getWidth(), H=plotH(); double sr=proc.getSampleRate()>0?proc.getSampleRate():48000;
        g.setColour(ui::screen); g.fillRoundedRectangle(0,0,W,H,8);
        g.setFont(ui::font(11));
        const std::pair<double,const char*> fm[]={{50,"50"},{100,"100"},{200,"200"},{500,"500"},{1000,"1k"},{2000,"2k"},{5000,"5k"},{10000,"10k"}};
        for(auto& m:fm){ float x=xOf(m.first); g.setColour(ui::screen2.brighter(0.1f)); g.fillRect(x,2.f,1.f,H-4);
            g.setColour(ui::sdim); g.drawText(m.second,(int)x+3,(int)H-15,34,12,Justification::left); }
        for(int db:{-12,-6,0,6,12}){ g.setColour(db==0?Colour(0xff40556b):ui::screen2.brighter(0.1f)); g.fillRect(2.f,yOf((float)db),W-4,1.f);
            g.setColour(ui::sdim); g.drawText((db>0?"+":"")+String(db),(int)W-30,(int)yOf((float)db)-12,26,12,Justification::right); }
        Path sp; sp.startNewSubPath(0,H);
        for(float x=0;x<=W;x+=3){ int a=jlimit(1,FFT/2-1,(int)(hzAt(x)*FFT/sr)), b=jlimit(a,FFT/2-1,(int)(hzAt(x+3)*FFT/sr));
            float v=-100; for(int i=a;i<=b;i++) v=jmax(v,spec[i]); sp.lineTo(x,jlimit(0.f,H,-v/90.f*H)); }
        sp.lineTo(W,H); sp.closeSubPath(); g.setColour(Colour(0x385f86a8)); g.fillPath(sp);

        Biquad q[N]; bool on[N];
        for(int i=0;i<N;i++){ auto& b=bands()[i]; on[i]=proc.get(b.on)>0.5f;
            q[i].design(b.type,sr,proc.get(b.f),b.g==NUM?0:proc.get(b.g),b.q==NUM?0.8:proc.get(b.q)); }
        auto trace=[&](int only){ Path p; for(float x=0;x<=W;x+=2){ double hz=hzAt(x); float db=0;
                for(int i=0;i<N;i++) if(on[i]&&(only<0||only==i)) db+=q[i].mag(hz,sr);
                float y=jlimit(1.f,H-1,yOf(db)); if(x==0) p.startNewSubPath(x,y); else p.lineTo(x,y); } return p; };
        if(on[sel]){ Path f=trace(sel); f.lineTo(W,yOf(0)); f.lineTo(0,yOf(0)); f.closeSubPath();
            g.setColour(Colour(bands()[sel].col).withAlpha(0.22f)); g.fillPath(f); }
        g.setColour(Colours::white); g.strokePath(trace(-1),PathStrokeType(2.2f));
        for(int i=0;i<N;i++){ auto n=node(i); Colour c=on[i]?Colour(bands()[i].col):ui::sdim;
            if(i==sel){ g.setColour(c.withAlpha(0.3f)); g.fillEllipse(n.x-14,n.y-14,28,28); }
            g.setColour(c); g.fillEllipse(n.x-8,n.y-8,16,16);
            g.setColour(ui::screen); g.setFont(ui::font(11,true)); g.drawText(String(i+1),(int)n.x-8,(int)n.y-8,16,16,Justification::centred); }

        auto& b=bands()[sel]; float f=proc.get(b.f);
        String t=String(b.name)+"   "+(f<1000?String(roundToInt(f))+" Hz":String(f/1000,2)+" kHz");
        if(b.g!=NUM) t<<"   "<<String(proc.get(b.g),1)<<" dB";
        if(b.q!=NUM) t<<"   Q "<<String(proc.get(b.q),2);
        g.setColour(ui::ink); g.setFont(ui::font(13,true)); g.drawText(t,2,(int)H+6,420,16,Justification::left);
        g.setColour(ui::dim); g.setFont(ui::font(12)); g.drawText("Arrastra un punto. Rueda: ancho (Q). Doble clic: restablecer.",(int)W-430,(int)H+6,428,16,Justification::right); }

    int nearest(Point<float> p) const { int best=-1; float d=20; for(int i=0;i<N;i++){ float x=node(i).getDistanceFrom(p); if(x<d){d=x;best=i;} } return best; }
    void touch(bool begin){ auto& b=bands()[drag]; ui::gesture(proc.state,b.f,begin); if(b.g!=NUM) ui::gesture(proc.state,b.g,begin); }
    void mouseDown(const MouseEvent& e) override { drag=nearest(e.position); if(drag>=0){ sel=drag; touch(true); repaint(); } }
    void mouseDrag(const MouseEvent& e) override { if(drag<0) return; auto& b=bands()[drag];
        ui::set(proc.state,b.f,jlimit(defs[b.f].lo,defs[b.f].hi,(float)hzAt(e.position.x)));
        if(b.g!=NUM) ui::set(proc.state,b.g,jlimit(defs[b.g].lo,defs[b.g].hi,(plotH()*0.5f-e.position.y)/(plotH()*0.5f)*15));
        repaint(); }
    void mouseUp(const MouseEvent&) override { if(drag>=0) touch(false); drag=-1; }
    void mouseDoubleClick(const MouseEvent& e) override { int i=nearest(e.position); if(i<0) return; auto& b=bands()[i];
        proc.set(b.f,defs[b.f].def); if(b.g!=NUM) proc.set(b.g,defs[b.g].def); if(b.q!=NUM) proc.set(b.q,defs[b.q].def); repaint(); }
    void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& w) override { int i=nearest(e.position); if(i<0) i=sel; auto& b=bands()[i];
        if(b.q==NUM) return; sel=i; proc.set(b.q,jlimit(0.3f,6.f,proc.get(b.q)*std::pow(2.f,w.deltaY))); repaint(); }
};

struct Panel { const char* title; int on; int x,y,w,h; uint32 col; };
static const Panel panels[]={
 {"SALT Tune Artist",TUNE_ON,16,80,1148,262,0xff48eed0},
 {"Ecualizador",EQ1_ON,16,350,876,262,0xff0fa893},
 {"Smoothie",SOOTHE_ON,900,350,264,262,0xff6f5ce6},
 {"Compresor",COMP_ON,16,620,460,166,0xffe5604a},
 {"Saturaci\xc3\xb3n",SAT_ON,484,620,236,166,0xffd98a12},
 {"De-esser",DS_ON,728,620,124,166,0xff0fa893},
 {"Est\xc3\xa9reo",ST_ON,860,620,112,166,0xff6f5ce6},
 {"Salida",-1,980,620,184,166,0xffffc857}};

struct Knob { P id; const char* name; int panel,x,y,w,h,skin; };
static const Knob knobList[]={
 {SPEED,"Velocidad",0,40,154,130,136,1},{HUMAN,"Humanizar",0,184,176,104,108,1},
 {FLEX,"Flex",0,892,176,104,108,1},{TUNE_AMT,"Correcci\xc3\xb3n",0,1010,154,130,136,1},
 {SOOTHE_AMT,"Cantidad",2,972,512,120,94,0},
 {MAKEUP,"Ganancia",3,30,664,104,112,2},
 {DRIVE,"Drive",4,612,656,96,92,0},
 {DS_AMT,"Cantidad",5,740,664,84,92,0},
 {WIDTH,"Anchura",6,870,664,92,100,0},
 {OUT,"Volumen",7,990,664,100,100,0}};

// lienzo fijo de 1180x796; el editor lo escala al tamano de la ventana
struct Panelboard : Component {
    static const int W=1180, H=992;
    OwnedArray<TextButton> wall;
    Proc& proc; ComboBox style,key,scale; TextButton prev{"<"},next{">"},ai{"IA: mejorar mi voz"},send{"Pedir"},notes{"Restablecer notas"};
    TextEditor box; Label msg; OwnedArray<Slider> knobs; OwnedArray<ToggleButton> toggles;
    OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sa; OwnedArray<AudioProcessorValueTreeState::ButtonAttachment> ba;
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> ka,ca;
    Keys keys; EqGraph eq; Seg cmode,smode; Slider reduction, ratio; std::unique_ptr<ParameterAttachment> thr;
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> ratioAt;
    bool waiting=false; int ticks=0, holdTicks=0; float shownCents=0, meterDb=-60, holdDb=-60, shownGr=0;

    Panelboard(Proc& p):proc(p),keys(p),eq(p),
        cmode(p.state,CMODE,{"Limpio","Opto",ui::tr("S\xc3\xb3lido")},ui::coral),
        smode(p.state,SMODE,{"Cinta",ui::tr("V\xc3\xa1lvula"),"Transistor"},ui::amber){
        for(auto* c:std::initializer_list<Component*>{&style,&prev,&next,&key,&scale,&ai,&send,&notes,&box,&msg,&keys,&eq,&cmode,&smode,&reduction,&ratio}) addAndMakeVisible(c);
        style.setBounds(206,18,252,32); prev.setBounds(176,18,28,32); next.setBounds(460,18,28,32);
        ai.setBounds(502,18,170,32); box.setBounds(684,18,400,32); send.setBounds(1092,18,72,32);
        msg.setBounds(498,52,666,22); msg.setFont(ui::font(13));
        ai.setColour(TextButton::buttonColourId,ui::violet); ai.setColour(TextButton::textColourOffId,Colours::white);
        send.setColour(TextButton::buttonColourId,ui::teal); send.setColour(TextButton::textColourOffId,Colours::white);
        box.setFont(ui::font(14)); box.setIndents(10,8);
        box.setTextToShowWhenEmpty(ui::tr("Pide: m\xc3\xa1s brillo, menos graves..."),ui::dim);
        style.setTextWhenNothingSelected("Estilo de artista...");
        for(int i=0;i<(int)styles.size();i++) style.addItem(styles[i].name,i+1);
        style.onChange=[this]{ int i=style.getSelectedId()-1; if(i>=0) proc.applyStyle(styles[(size_t)i]); };
        auto step=[this](int d){ int n=(int)styles.size(), i=style.getSelectedId()-1; i=i<0?(d>0?0:n-1):(i+d+n)%n; style.setSelectedId(i+1); };
        prev.onClick=[step]{ step(-1); }; next.onClick=[step]{ step(1); };

        key.setBounds(718,90,84,28); scale.setBounds(810,90,142,28); notes.setBounds(962,90,148,28);
        key.addItemList({"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"},1);
        scale.addItemList({ui::tr("Crom\xc3\xa1tica"),"Mayor","Menor"},1);
        ka=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"key",key);
        ca=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.state,"scale",scale);
        notes.onClick=[this]{ for(int i=0;i<12;i++) proc.set((P)(NOTE0+i),0); };
        keys.setBounds(320,254,540,80);
        eq.setBounds(28,388,852,216);

        for(auto& k:knobList){ auto* s=knobs.add(new Slider(Slider::RotaryHorizontalVerticalDrag,Slider::TextBoxBelow));
            dress(*s,k.skin,Colour(panels[k.panel].col),k.w,k.name); s->setBounds(k.x,k.y,k.w,k.h);
            sa.add(new AudioProcessorValueTreeState::SliderAttachment(proc.state,defs[k.id].id,*s)); setUnits(*s,k.id); }

        // compresor: la rueda de reduccion es el umbral al reves (mas giro = mas compresion)
        reduction.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); reduction.setTextBoxStyle(Slider::TextBoxBelow,false,104,18);
        dress(reduction,2,ui::coral,104,"Reducci\xc3\xb3n"); reduction.setBounds(358,664,104,112);
        reduction.setRange(0,48,0.01); reduction.setDoubleClickReturnValue(true,20);
        reduction.textFromValueFunction=[](double v){ return String(roundToInt(v/48*100)); };
        reduction.valueFromTextFunction=[](const String& t){ return t.getDoubleValue()*0.48; };
        thr=std::make_unique<ParameterAttachment>(*proc.state.getParameter("thr"),[this](float v){ reduction.setValue(-v,dontSendNotification); });
        thr->sendInitialUpdate();
        reduction.onDragStart=[this]{ thr->beginGesture(); }; reduction.onDragEnd=[this]{ thr->endGesture(); };
        reduction.onValueChange=[this]{ thr->setValueAsPartOfGesture(-(float)reduction.getValue()); };
        ratio.setSliderStyle(Slider::LinearHorizontal); ratio.setTextBoxStyle(Slider::TextBoxRight,false,44,18);
        ratio.setTitle("Ratio"); ratio.setColour(Slider::thumbColourId,ui::coral); ratio.setColour(Slider::trackColourId,ui::coral);
        ratio.setColour(Slider::backgroundColourId,ui::line); ratio.setColour(Slider::textBoxTextColourId,ui::ink); ratio.setBounds(204,762,160,18);
        ratioAt=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.state,"ratio",ratio);
        ratio.textFromValueFunction=[](double v){ return String(v,1)+":1"; }; ratio.updateText();
        cmode.setBounds(262,627,200,22); smode.setBounds(494,754,216,22);

        for(auto& q:panels) if(q.on>=0){ auto* t=toggles.add(new ToggleButton()); addAndMakeVisible(t);
            t->setColour(ToggleButton::tickColourId,Colour(q.col==0xff48eed0?0xff0fa893:q.col)); t->setTitle(ui::tr(q.title));
            t->setBounds(q.x+8,q.y+8,32,20); ba.add(new AudioProcessorValueTreeState::ButtonAttachment(proc.state,defs[q.on].id,*t)); }
        // el interruptor del ecualizador manda sobre sus tres grupos de bandas
        toggles[1]->onClick=[this]{ float v=toggles[1]->getToggleState()?1.f:0.f; proc.set(EQ2_ON,v); proc.set(BRI_ON,v); };
        ai.onClick=[this]{ proc.listen(); waiting=true; ticks=0; };
        send.onClick=[this]{ msg.setText(proc.ask(box.getText()),dontSendNotification); };
        box.onReturnKey=send.onClick;
        for(int i=0;i<(int)styles.size();i++){ auto* t=wall.add(new TextButton(Proc::shortName(i))); addAndMakeVisible(t);
            t->setBounds(26+(i%8)*141,826+(i/8)*26,138,23); t->setColour(TextButton::buttonColourId,Colour(0xff222b39));
            t->setColour(TextButton::buttonOnColourId,ui::violet); t->setColour(TextButton::textColourOnId,Colours::white);
            t->onClick=[this,i]{ proc.applyStyle(styles[(size_t)i]); msg.setText("Estilo "+Proc::shortName(i),dontSendNotification); }; }
        setSize(W,H); refresh(); }

    void dress(Slider& s,int skin,Colour col,int w,const char* name){
        s.getProperties().set("skin",skin); s.setColour(Slider::rotarySliderFillColourId,col);
        s.setColour(Slider::textBoxTextColourId,skin==1?Colours::white:ui::ink);
        s.setTextBoxStyle(Slider::TextBoxBelow,false,w,18); s.setTitle(ui::tr(name)); addAndMakeVisible(s); }
    void parentHierarchyChanged() override { for(auto* s:knobs) s->sendLookAndFeelChange(); reduction.sendLookAndFeelChange(); ratio.sendLookAndFeelChange(); }

    static void setUnits(Slider& s,P id){
        s.textFromValueFunction=[id](double v)->String{
            if(id==SPEED) return String(roundToInt(v))+" ms";
            if(id==MAKEUP||id==OUT) return (v>0.04?"+":"")+String(std::abs(v)<0.05?0.0:v,1)+" dB";
            return String(roundToInt(v*100))+"%"; };
        s.valueFromTextFunction=[id](const String& t){ double v=t.getDoubleValue(); return (id==SPEED||id==MAKEUP||id==OUT)?v:v/100.0; };
        s.updateText(); }

    void refresh(){
        int cur=proc.current.load();
        for(int i=0;i<wall.size();i++) wall[i]->setToggleState(i==cur,dontSendNotification);
        if(style.getSelectedId()!=cur+1) style.setSelectedId(cur+1,dontSendNotification);
        auto on=[this](int i){ return i<0||proc.get((P)i)>0.5f; };
        for(int i=0;i<knobs.size();i++) knobs[i]->setAlpha(on(panels[knobList[i].panel].on)?1.f:0.35f);
        reduction.setAlpha(on(COMP_ON)?1.f:0.35f); cmode.setAlpha(on(COMP_ON)?1.f:0.5f); smode.setAlpha(on(SAT_ON)?1.f:0.5f);
        ratio.setVisible(cmode.value==0); }

    void tick(){
        if(waiting){ ticks++;
            int pct=jlimit(0,100,(int)(100*proc.heard/jmax(1.0,proc.getSampleRate()*5)));
            msg.setText("Escuchando tu voz... "+String(pct)+"%  (dale a play y canta)",dontSendNotification);
            if(proc.left<=0 || ticks>24*20){ proc.left=0; waiting=false; msg.setText(proc.apply(),dontSendNotification); } }
        meterDb=Decibels::gainToDecibels(proc.chain.level,-60.f);
        if(meterDb>=holdDb){ holdDb=meterDb; holdTicks=36; } else if(--holdTicks<0) holdDb=jmax(meterDb,holdDb-1.0f);
        shownGr+=((proc.get(COMP_ON)>0.5f?proc.chain.gr:0)-shownGr)*0.4f;
        float f=proc.chain.f0; keys.sung=-1;
        if(f>0 && proc.get(TUNE_ON)>0.5f) keys.sung=((roundToInt(69+12*std::log2(proc.chain.target(f)/440))%12)+12)%12;
        eq.analyse(); refresh(); repaint(); }

    void paint(Graphics& g) override {
        using namespace ui;
        g.setGradientFill(ColourGradient(Colour(0xff1a2030),0,0,bg,0,(float)H,false)); g.fillAll();
        auto plate=[&](Rectangle<float> r,Colour top,Colour accent){
            g.setColour(Colours::black.withAlpha(0.45f)); g.fillRoundedRectangle(r.translated(0,4),12);
            g.setGradientFill(ColourGradient(top.brighter(0.12f),0,r.getY(),top.darker(0.35f),0,r.getBottom(),false)); g.fillRoundedRectangle(r,12);
            g.setColour(accent.withAlpha(0.55f)); g.drawRoundedRectangle(r.reduced(0.5f),12,1.3f);
            g.setGradientFill(ColourGradient(accent,r.getX(),0,accent.withAlpha(0.0f),r.getRight(),0,false)); g.fillRect(r.getX()+12,r.getY()+1,r.getWidth()-24,3.0f);
            for(float x:{r.getX()+5,r.getRight()-11}){ g.setColour(Colour(0xff6b7686)); g.fillEllipse(x,r.getBottom()-11,6,6);
                g.setColour(Colour(0xff11151c)); g.drawLine(x+1,r.getBottom()-8,x+5,r.getBottom()-8,1.2f); } };
        plate({16.0f,794.0f,1148.0f,188.0f},card,violet);
        g.setColour(ink); g.setFont(font(15,true)); g.drawText("ARTISTAS  -  pulsa uno",30,802,300,18,Justification::left);
        g.setGradientFill(ColourGradient(mint,18,14,violet,170,54,false)); g.setFont(Font(32.0f,Font::bold)); g.drawText("FX-SALT",18,14,156,40,Justification::left);
        for(int i=0;i<5;i++){ g.setColour(i%2?coral:teal); g.fillRect(20+i*11,56,8,8); }
        for(int i=0;i<8;i++){ auto& q=panels[i]; Rectangle<float> r((float)q.x,(float)q.y,(float)q.w,(float)q.h);
            plate(r,i==0?screen:i==3?cream:card,Colour(q.col));
            g.setColour(i==0?Colours::white:ink); g.setFont(font(15,true));
            g.drawText(tr(q.title),q.x+(q.on<0?14:46),q.y+9,200,18,Justification::left); }
        g.setFont(font(13,true));
        for(auto& k:knobList){ g.setColour(k.skin==1?sdim:dim); g.drawText(tr(k.name),k.x,k.y-16,k.w,15,Justification::centred); }
        g.setColour(ink); g.drawText(tr("Reducci\xc3\xb3n"),358,648,104,15,Justification::centred);
        drawTuner(g); drawSoothe(g); drawVu(g); drawSat(g); drawDess(g); drawMeter(g); }

    void drawTuner(Graphics& g){
        using namespace ui;
        static const char* names[]={"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"};
        float f=proc.chain.f0, cx=590, cy=182; bool on=proc.get(TUNE_ON)>0.5f, has=on&&f>0;
        String note="--"; float cents=0;
        if(has){ float m=69+12*std::log2(f/440); int n=roundToInt(m); note=names[((n%12)+12)%12]; cents=(m-n)*100; }
        shownCents+=(cents-shownCents)*0.35f; bool inTune=has&&std::abs(shownCents)<8; Colour c=inTune?mint:Colour(0xffffd27a);
        for(int i=0;i<41;i++){ float a=(i-20)*0.1f; bool lit=has&&std::abs((i-20)*2.5f-shownCents)<3.8f;
            float r0=72, r1=lit?92.f:(i==20?89.f:82.f);
            g.setColour(lit?c:(i==20?sdim:Colour(0xff31445a)));
            g.drawLine(cx+std::sin(a)*r0,cy-std::cos(a)*r0,cx+std::sin(a)*r1,cy-std::cos(a)*r1,lit?4.5f:2.f); }
        g.setGradientFill(ColourGradient(has?Colour(0xff17525a):screen2,cx,cy,screen,cx,cy+68,true)); g.fillEllipse(cx-64,cy-64,128,128);
        g.setColour(has?c:Colour(0xff31445a)); g.drawEllipse(cx-64,cy-64,128,128,2.5f);
        g.setColour(has?Colours::white:sdim); g.setFont(font(48,true)); g.drawText(note,(int)cx-64,(int)cy-34,128,50,Justification::centred);
        int ct=roundToInt(shownCents);
        String t=!on?String("apagado"):!has?String("canta algo"):inTune?String("afinado"):(ct>0?"+":"")+String(ct)+" cents";
        g.setColour(has?c:sdim); g.setFont(font(13,true)); g.drawText(t,(int)cx-55,(int)cy+20,110,18,Justification::centred);
        g.setColour(sdim); g.setFont(font(12)); g.drawText("Toca una tecla para activar o quitar esa nota",32,312,280,16,Justification::left); }

    void drawSoothe(Graphics& g){
        using namespace ui;
        g.setColour(screen); g.fillRoundedRectangle(912,388,240,104,8);
        bool on=proc.get(SOOTHE_ON)>0.5f; Path p; p.startNewSubPath(920,404);
        for(int i=0;i<Smoother::B;i++){ float v=on?jlimit(0.f,1.f,proc.chain.sm.red[i]):0; p.lineTo(920.f+i*9.7f,404+v*68); }
        p.lineTo(1143,404); Path fill(p); fill.closeSubPath();
        g.setColour(violet.withAlpha(0.55f)); g.fillPath(fill); g.setColour(Colour(0xffb6a9ff)); g.strokePath(p,PathStrokeType(2,PathStrokeType::curved));
        g.setColour(sdim); g.setFont(font(11)); g.drawText("200 Hz",920,474,60,12,Justification::left); g.drawText("12 kHz",1084,474,60,12,Justification::right); }

    void drawVu(Graphics& g){
        using namespace ui; const Colour ink(0xff16222d);
        Rectangle<float> r(146,656,200,102);
        g.setColour(Colour(0xff05070a)); g.fillRoundedRectangle(r.expanded(5),8);
        g.setGradientFill(ColourGradient(Colour(0xfffff6d8),246,656,Colour(0xfff1dca4),246,758,false)); g.fillRoundedRectangle(r,5);
        const float cx=246, cy=766; // 0 dB a la derecha, la aguja cae hacia la izquierda al comprimir
        auto ang=[](float db){ return 0.72f-jlimit(0.f,20.f,db)/20.f*1.44f; };
        g.setFont(font(11,true));
        for(int db:{0,3,5,7,10,15,20}){ float a=ang((float)db); g.setColour(db>=10?coral:ink);
            g.drawLine(cx+std::sin(a)*80,cy-std::cos(a)*80,cx+std::sin(a)*88,cy-std::cos(a)*88,1.5f);
            g.drawText(String(db),(int)(cx+std::sin(a)*98)-10,(int)(cy-std::cos(a)*98)-6,20,12,Justification::centred); }
        g.setColour(ink); g.drawText(tr("dB de compresi\xc3\xb3n"),176,716,140,14,Justification::centred);
        float a=ang(shownGr); g.drawLine(cx+std::sin(a)*26,cy-std::cos(a)*26,cx+std::sin(a)*90,cy-std::cos(a)*90,2); }

    void drawSat(Graphics& g){
        using namespace ui;
        g.setColour(screen); g.fillRoundedRectangle(496,656,92,90,8);
        g.setColour(Colour(0xff31445a)); g.drawHorizontalLine(701,500,584); g.drawVerticalLine(542,660,742);
        bool on=proc.get(SAT_ON)>0.5f; float d=proc.get(DRIVE); int m=roundToInt(proc.get(SMODE));
        Path p; for(int i=0;i<=80;i++){ float x=(i-40)/40.f, y=on?Chain::shape(x,d,m):x; float py=701-jlimit(-1.2f,1.2f,y)*34;
            if(i==0) p.startNewSubPath(502.f+i,py); else p.lineTo(502.f+i,py); }
        g.setColour(Colour(0xffffc15c)); g.strokePath(p,PathStrokeType(2.2f)); }

    void drawDess(Graphics& g){
        using namespace ui;
        g.setColour(line); g.fillRoundedRectangle(740,764,100,8,4);
        g.setColour(teal); g.fillRoundedRectangle(740,764,100*jlimit(0.f,1.f,proc.get(DS_ON)>0.5f?proc.chain.dess:0),8,4); }

    void drawMeter(Graphics& g){
        using namespace ui;
        const int N=22; int lit=roundToInt(jlimit(0.f,1.f,(meterDb+60)/60)*N), hold=roundToInt(jlimit(0.f,1.f,(holdDb+60)/60)*N)-1;
        for(int i=0;i<N;i++){ float db=-60+60.f*(i+1)/N; Colour c=db>-3?Colour(0xffe5364a):db>-12?amber:teal;
            g.setColour(i<lit||(i==hold&&holdDb>-59)?c:line); g.fillRoundedRectangle(1112,758-i*5.f,34,3.6f,1.5f); }
        g.setColour(meterDb>-1?Colour(0xffe5364a):ink); g.setFont(font(11,true));
        g.drawText(holdDb>-59?String(holdDb,1)+" dB":String("-inf"),1100,766,58,14,Justification::centred); }
};

struct Editor : AudioProcessorEditor, Timer {
    Look look; Panelboard board;
    Editor(Proc& p):AudioProcessorEditor(p),board(p){
        setLookAndFeel(&look); addAndMakeVisible(board);
        setResizable(true,true); setResizeLimits(826,694,1770,1488);
        getConstrainer()->setFixedAspectRatio((double)Panelboard::W/Panelboard::H);
        setSize(944,roundToInt(944.0*Panelboard::H/Panelboard::W)); startTimerHz(24); }
    ~Editor() override { setLookAndFeel(nullptr); }
    void resized() override { board.setTransform(AffineTransform::scale(getWidth()/(float)Panelboard::W)); }
    void paint(Graphics& g) override { g.fillAll(ui::bg); }
    void timerCallback() override { board.tick(); }
};
