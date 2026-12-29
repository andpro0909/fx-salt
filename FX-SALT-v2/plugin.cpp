#include <juce_audio_utils/juce_audio_utils.h>
#include "dsp.h"
using namespace juce;

struct Def { const char* id; const char* name; float lo,hi,def; int type; }; // 0 knob,1 on/off,2 key,3 scale,4 comp,5 sat,6 nota
static const Def defs[NUM]={
 {"tune_on","1 Tune ON",0,1,1,1},{"key","1 Tune: tono",0,11,0,2},{"scale","1 Tune: escala",0,2,0,3},{"speed","1 Tune: suavidad (ms)",0,200,30,0},
 {"ds_on","3 De-esser ON",0,1,1,1},{"ds","3 De-esser: cantidad",0,1,0.5f,0},
 {"eq1_on","2 EQ limpieza ON",0,1,1,1},{"lowcut","2 Corte de graves (Hz)",20,250,90,0},{"mud","2 Barro 300 Hz (dB)",-12,12,-2,0},{"pres","2 Presencia 3.5k (dB)",-12,12,2,0},
 {"comp_on","4 Compresor ON",0,1,1,1},{"thr","4 Umbral (dB)",-48,0,-20,0},{"ratio","4 Ratio",1,12,3,0},{"makeup","4 Ganancia (dB)",0,18,4,0},
 {"sat_on","5 Saturacion ON",0,1,1,1},{"drive","5 Saturacion: cantidad",0,1,0.15f,0},
 {"bri_on","6 Brillo ON",0,1,1,1},{"bright","6 Brillo (dB)",0,12,3,0},
 {"eq2_on","7 EQ color ON",0,1,1,1},{"body","7 Cuerpo (dB)",-12,12,0,0},{"mid","7 Medios (dB)",-12,12,0,0},{"air","7 Aire (dB)",-12,12,1,0},
 {"st_on","8 Stereo ON",0,1,1,1},{"width","8 Anchura",0,1,0.25f,0},
 {"out","9 Volumen salida (dB)",-18,12,0,0},
 {"soo_on","Suavizador ON",0,1,1,1},{"soo","Suavizador",0,1,0.4f,0},{"tune_amt","Tune: correccion",0,1,1,0},
 {"f_body","EQ: Hz cuerpo",60,500,180,0},{"f_mud","EQ: Hz barro",100,1000,300,0},{"f_mid","EQ: Hz medios",400,4000,1200,0},
 {"f_pres","EQ: Hz presencia",1500,8000,3500,0},{"f_bri","EQ: Hz brillo",4000,12000,8000,0},{"f_air","EQ: Hz aire",8000,18000,12000,0},
 {"q_mud","EQ: Q barro",0.3f,6,0.8f,0},{"q_mid","EQ: Q medios",0.3f,6,0.8f,0},{"q_pres","EQ: Q presencia",0.3f,6,0.8f,0},
 {"cmode","Compresor: modo",0,2,1,4},{"smode","Saturacion: modo",0,2,0,5},
 {"human","Tune: humanizar",0,1,0,0},{"flex","Tune: flex",0,1,0,0},
 {"n0","Nota Do",0,2,0,6},{"n1","Nota Do#",0,2,0,6},{"n2","Nota Re",0,2,0,6},{"n3","Nota Re#",0,2,0,6},{"n4","Nota Mi",0,2,0,6},{"n5","Nota Fa",0,2,0,6},
 {"n6","Nota Fa#",0,2,0,6},{"n7","Nota Sol",0,2,0,6},{"n8","Nota Sol#",0,2,0,6},{"n9","Nota La",0,2,0,6},{"n10","Nota La#",0,2,0,6},{"n11","Nota Si",0,2,0,6}};

struct Style { const char* name; float speed,amt,human,mud,pres,thr,ratio,drive; int sat,comp; float bright,body,air,width,smooth,ds; };
// puntos de partida orientativos, no la cadena real de cada artista
static const std::vector<Style> styles={
 // nombre                          vel  corr  hum   barro pres  umbral ratio drive sat comp brillo cuerpo aire ancho suav  dees
 {"Tipo Saiko (melodico urbano)",    5,  1,   0,    -3,   2.5f, -25,  4.5f, .20f, 0,1,  4,   1.5f, 3,  .45f, .55f, .6f},
 {"Tipo Quevedo (grave y claro)",   12,  1,   .1f,  -3.5f,2.5f, -23,  4,    .18f, 1,1,  3,   2.5f, 2,  .30f, .45f, .55f},
 {"Tipo Mvrk (melodico, espacioso)", 8,  1,   .05f, -3,   2,    -24,  4,    .22f, 0,1,  4,   1,    4,  .55f, .50f, .55f},
 {"Tipo La Pantera (directo)",      15,  1,   .15f, -2.5f,3,    -22,  4,    .28f, 2,2,  3,   1.5f, 1.5f,.25f,.45f, .5f},
 {"Tipo Mora (suave nocturno)",     20,  1,   .2f,  -3,   1.5f, -24,  3.5f, .15f, 0,1,  3,   2,    3,  .45f, .50f, .5f},
 {"Tipo Myke Towers (rapeado)",     20,  .9f, .15f, -2.5f,2.5f, -23,  4.5f, .22f, 2,2,  2.5f,2,    1,  .20f, .40f, .55f},
 {"Tipo Feid (limpio moderno)",     10,  1,   .1f,  -3,   2,    -22,  3.5f, .15f, 0,1,  3.5f,1,    2.5f,.35f,.45f, .55f},
 {"Tipo Rauw Alejandro (pop urbano)",8,  1,   .1f,  -3.5f,2.5f, -24,  4,    .18f, 0,1,  4.5f,0,    3,  .45f, .50f, .6f},
 {"Tipo Anuel (trap duro)",          2,  1,   0,    -3,   3,    -26,  6,    .35f, 2,2,  3,   1.5f, 1,  .35f, .50f, .55f},
 {"Tipo Bad Bunny (urbano)",        10,  1,   .1f,  -2,   2,    -24,  4,    .25f, 1,1,  3,   3,    1,  .30f, .40f, .5f},
 {"Tipo Bad Gyal (autotune pop)",    0,  1,   0,    -4,   3,    -25,  5,    .20f, 0,2,  5,   -1,   3,  .50f, .55f, .65f},
 {"Tipo Travis Scott (autotune duro)",0, 1,   0,    -3,   3,    -26,  6,    .35f, 1,1,  4,   1,    2,  .50f, .50f, .55f},
 {"Tipo Drake (calido)",            35,  .85f,.25f, -2,   1.5f, -22,  3.5f, .18f, 1,1,  2,   2.5f, 1.5f,.25f,.35f, .45f},
 {"Tipo The Weeknd (brillante 80s)",20,  1,   .2f,  -3,   2,    -23,  3.5f, .15f, 0,1,  4,   0,    4,  .60f, .45f, .55f},
 {"Tipo Billie Eilish (suave, cercana)",80,.7f,.5f, -1,   0,    -30,  4,    .08f, 0,1,  2,   3,    5,  .45f, .35f, .45f},
 {"Tipo Rosalia (brillante)",       25,  .9f, .3f,  -4,   3,    -22,  3.5f, .15f, 1,1,  5,   -1,   3,  .35f, .45f, .55f},
 {"Tipo Duki",2,1,0,-3,3,-26,6,0.33f,2,2,3.5f,1,2,0.4f,0.5f,0.55f},
 {"Tipo Eladio Carrion",25,0.85f,0.2f,-2.5f,2.8f,-23,4.5f,0.24f,2,2,2,3,1,0.2f,0.4f,0.5f},
 {"Tipo Bryant Myers",2,1,0,-3,3,-26,6,0.33f,2,2,2.5f,3,2,0.4f,0.5f,0.55f},
 {"Tipo Arcangel",10,1,0.08f,-3,2,-24,4,0.2f,0,1,4,0.5f,3,0.45f,0.5f,0.55f},
 {"Tipo De La Ghetto",10,1,0.08f,-3,2,-24,4,0.2f,0,1,3.5f,1.5f,3,0.45f,0.5f,0.55f},
 {"Tipo Ozuna",18,0.95f,0.15f,-3.5f,2.5f,-22,3.5f,0.14f,0,1,4.5f,0,3,0.45f,0.45f,0.6f},
 {"Tipo J Balvin",18,0.95f,0.15f,-3.5f,2.5f,-22,3.5f,0.14f,0,1,4,1,3,0.45f,0.45f,0.6f},
 {"Tipo Karol G",18,0.95f,0.15f,-3.5f,2.5f,-22,3.5f,0.14f,0,1,4.75f,-0.5f,3,0.45f,0.45f,0.6f},
 {"Tipo Maluma",45,0.8f,0.35f,-1.5f,1,-27,3.5f,0.1f,1,1,1.75f,3,4,0.4f,0.35f,0.45f},
 {"Tipo Nicky Jam",10,1,0.08f,-3,2,-24,4,0.2f,0,1,2.75f,3,3,0.45f,0.5f,0.55f},
 {"Tipo Daddy Yankee",25,0.85f,0.2f,-2.5f,2.8f,-23,4.5f,0.24f,2,2,3,1,1,0.2f,0.4f,0.5f},
 {"Tipo Don Omar",25,0.85f,0.2f,-2.5f,2.8f,-23,4.5f,0.24f,2,2,1.75f,3.5f,1,0.2f,0.4f,0.5f},
 {"Tipo Jhayco",2,1,0,-3,3,-26,6,0.33f,2,2,4,0,2,0.4f,0.5f,0.55f},
 {"Tipo Young Miko",10,1,0.08f,-3,2,-24,4,0.2f,0,1,4,0.5f,3,0.45f,0.5f,0.55f},
 {"Tipo Cris Mj",2,1,0,-3,3,-26,6,0.33f,2,2,3.75f,0.5f,2,0.4f,0.5f,0.55f},
 {"Tipo FloyyMenor",2,1,0,-3,3,-26,6,0.33f,2,2,4.25f,-0.5f,2,0.4f,0.5f,0.55f},
 {"Tipo Trueno",25,0.85f,0.2f,-2.5f,2.8f,-23,4.5f,0.24f,2,2,2.5f,2,1,0.2f,0.4f,0.5f},
 {"Tipo Milo J",45,0.8f,0.35f,-1.5f,1,-27,3.5f,0.1f,1,1,1.5f,3.5f,4,0.4f,0.35f,0.45f},
 {"Tipo Bizarrap",18,0.95f,0.15f,-3.5f,2.5f,-22,3.5f,0.14f,0,1,5,-1,3,0.45f,0.45f,0.6f},
 {"Tipo Morad",2,1,0,-3,3,-26,6,0.33f,2,2,3,2,2,0.4f,0.5f,0.55f},
 {"Tipo Beny Jr",2,1,0,-3,3,-26,6,0.33f,2,2,3.25f,1.5f,2,0.4f,0.5f,0.55f},
 {"Tipo JC Reyes",25,0.85f,0.2f,-2.5f,2.8f,-23,4.5f,0.24f,2,2,2.25f,2.5f,1,0.2f,0.4f,0.5f},
 {"Tipo Omar Courtz",10,1,0.08f,-3,2,-24,4,0.2f,0,1,4.25f,0,3,0.45f,0.5f,0.55f},
 {"Tipo Kendrick Lamar",25,0.85f,0.2f,-2.5f,2.8f,-23,4.5f,0.24f,2,2,2.75f,1.5f,1,0.2f,0.4f,0.5f},
 {"Tipo Kanye West",2,1,0,-3,3,-26,6,0.33f,2,2,2.75f,2.5f,2,0.4f,0.5f,0.55f},
 {"Tipo Future",2,1,0,-3,3,-26,6,0.33f,2,2,2.25f,3.5f,2,0.4f,0.5f,0.55f},
 {"Tipo Playboi Carti",2,1,0,-3,3,-26,6,0.33f,2,2,4.5f,-1,2,0.4f,0.5f,0.55f},
 {"Tipo Post Malone",10,1,0.08f,-3,2,-24,4,0.2f,0,1,3,2.5f,3,0.45f,0.5f,0.55f},
 {"Tipo Ariana Grande",18,0.95f,0.15f,-3.5f,2.5f,-22,3.5f,0.14f,0,1,5.25f,-1.5f,3,0.45f,0.45f,0.6f},
 {"Tipo Dua Lipa",18,0.95f,0.15f,-3.5f,2.5f,-22,3.5f,0.14f,0,1,4.25f,0.5f,3,0.45f,0.45f,0.6f},
 {"Tipo Frank Ocean",45,0.8f,0.35f,-1.5f,1,-27,3.5f,0.1f,1,1,2.25f,2,4,0.4f,0.35f,0.45f},
 {"Voz limpia pop",                 40,  .8f, .3f,  -3,   2,    -20,  3,    .10f, 0,1,  3,   0,    2,  .20f, .40f, .5f}};

class Proc : public AudioProcessor {
public:
    AudioProcessorValueTreeState state;
    Chain chain;
    // audio de salida para el analizador del EQ
    static const int SCOPE=2048; std::array<float,SCOPE> scope{}; std::atomic<int> scopePos{0};
    // analisis para el asistente
    std::atomic<int> left{0}, current{-1};
    static String shortName(int i){ return String(styles[(size_t)i].name).replace("Tipo ","").upToFirstOccurrenceOf(" (",false,false); }
    double eAll=0,eLow=0,eSib=0,eAir=0,peak=0; long long n=0; std::atomic<int> heard{0}; Biquad fl,fs,fa;

    static AudioProcessorValueTreeState::ParameterLayout layout(){
        AudioProcessorValueTreeState::ParameterLayout l;
        for(auto& d:defs){ ParameterID id{d.id,1};
            if(d.type==1) l.add(std::make_unique<AudioParameterBool>(id,d.name,d.def>0.5f));
            else if(d.type==2) l.add(std::make_unique<AudioParameterChoice>(id,d.name,StringArray{"Do","Do#","Re","Re#","Mi","Fa","Fa#","Sol","Sol#","La","La#","Si"},0));
            else if(d.type==3) l.add(std::make_unique<AudioParameterChoice>(id,d.name,StringArray{"Cromatica","Mayor","Menor"},0));
            else if(d.type==4) l.add(std::make_unique<AudioParameterChoice>(id,d.name,StringArray{"Limpio","Opto","Solido"},(int)d.def));
            else if(d.type==5) l.add(std::make_unique<AudioParameterChoice>(id,d.name,StringArray{"Cinta","Valvula","Transistor"},(int)d.def));
            else if(d.type==6) l.add(std::make_unique<AudioParameterChoice>(id,d.name,StringArray{"Auto","Si","No"},0));
            else l.add(std::make_unique<AudioParameterFloat>(id,d.name,NormalisableRange<float>(d.lo,d.hi,0.01f),d.def)); }
        return l; }

    Proc():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo(),true).withOutput("Out",AudioChannelSet::stereo(),true)),
           state(*this,nullptr,"VozTotal",layout()){}

    void set(P i,float v){ auto* q=state.getParameter(defs[i].id); q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(v)); q->endChangeGesture(); }

    void prepareToPlay(double sr,int) override { chain.prepare(sr); fl.design(0,sr,150,0); fs.design(0,sr,5500,0); fa.design(0,sr,11000,0); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto o=b.getMainOutputChannelSet(); return (o==AudioChannelSet::mono()||o==AudioChannelSet::stereo()) && b.getMainInputChannelSet()==o; }

    void processBlock(AudioBuffer<float>& buf,MidiBuffer&) override {
        ScopedNoDenormals nd;
        for(int i=0;i<NUM;i++) chain.p[i]=state.getRawParameterValue(defs[i].id)->load();
        auto* L=buf.getWritePointer(0); auto* R=buf.getNumChannels()>1?buf.getWritePointer(1):nullptr;
        if(left>0) for(int i=0;i<buf.getNumSamples();i++){ float x=L[i];
            if(std::abs(x)<0.003f) continue; // ignora silencios
            float lo=x-fl.run(x), s=fs.run(x), a=fa.run(x);
            eAll+=x*x; eLow+=lo*lo; eSib+=s*s; eAir+=a*a; peak=std::max(peak,(double)std::abs(x)); n++; heard++; if(--left<=0) break; }
        chain.process(L,R,buf.getNumSamples());
        int w=scopePos.load(); for(int i=0;i<buf.getNumSamples();i++){ scope[(size_t)w]=L[i]; w=(w+1)%SCOPE; } scopePos=w; }

    void applyStyle(const Style& s){
        current=(int)(&s-styles.data());
        for(int i=FBODY;i<=QPRES;i++) set((P)i,defs[i].def);
        for(auto i:{TUNE_ON,DS_ON,EQ1_ON,COMP_ON,SAT_ON,BRI_ON,EQ2_ON,ST_ON,SOOTHE_ON}) set(i,1);
        const std::pair<P,float> v[]={{SPEED,s.speed},{TUNE_AMT,s.amt},{HUMAN,s.human},{FLEX,0},{LOWCUT,90},{MUD,s.mud},{PRES,s.pres},
            {THRESH,s.thr},{RATIO,s.ratio},{MAKEUP,4},{DRIVE,s.drive},{SMODE,(float)s.sat},{CMODE,(float)s.comp},{BRIGHT,s.bright},
            {BODY,s.body},{MID,0},{AIR,s.air},{WIDTH,s.width},{SOOTHE_AMT,s.smooth},{DS_AMT,s.ds}};
        for(auto& q:v) set(q.first,q.second); }

    void listen(){ eAll=eLow=eSib=eAir=peak=0; n=0; heard=0; left=(int)(getSampleRate()*5); }

    String apply(){
        if(n<1000 || eAll<=0) return "No he oido voz. Dale a play y vuelve a probar.";
        float rms=(float)(10*log10(eAll/n)), low=(float)(eLow/eAll), sib=(float)(eSib/eAll), air=(float)(eAir/eAll);
        for(auto i:{DS_ON,EQ1_ON,COMP_ON,BRI_ON,EQ2_ON}) set(i,1);
        set(THRESH,jlimit(-40.f,-8.f,rms+2)); set(RATIO,3.5f); set(MAKEUP,jlimit(0.f,12.f,-18-rms+3));
        set(LOWCUT,low>0.2f?120.f:80.f); set(MUD,low>0.2f?-4.f:-2.f);
        set(SOOTHE_ON,1); set(SOOTHE_AMT,0.5f); set(DS_AMT,sib>0.08f?0.8f:0.4f); set(BRIGHT,air<0.005f?5.f:2.f);
        return "Listo: nivel "+String(rms,0)+" dB, "+(low>0.2f?"quito graves, ":"graves bien, ")+(sib>0.08f?"controlo eses, ":"eses bien, ")+(air<0.005f?"subo brillo":"brillo suave")+(peak>0.98?" (ojo: la grabacion satura)":""); }

    float get(P i){ return state.getRawParameterValue(defs[i].id)->load(); }
    String ask(String t){
        t=t.toLowerCase(); String who;
        for(int pass=0;pass<2 && who.isEmpty();pass++) for(int i=0;i<(int)styles.size();i++){ String full=shortName(i).toLowerCase(), first=full.upToFirstOccurrenceOf(" ",false,false);
            if(pass==0 ? t.contains(full) : (first.length()>=4 && t.contains(first))){ applyStyle(styles[(size_t)i]); who=shortName(i); break; } }
        t=t.replace(" y ",",").replace(" pero ",",");
        StringArray parts, done; parts.addTokens(t,",.;","");
        for(auto& s:parts){ float k=(s.contains("menos")||s.contains("quita")||s.contains("baja"))?-1.f:1.f;
            auto has=[&](const char* w){ return s.contains(w); };
            auto move=[&](P i,float d,const char* what){ set(i,jlimit(defs[i].lo,defs[i].hi,get(i)+d*k)); done.add(what); };
            if(has("brill")||has("claridad")||has("agud")){ set(BRI_ON,1); move(BRIGHT,2,"brillo"); }
            if(has("grave")||has("cuerpo")){ set(EQ2_ON,1); move(BODY,2.5f,"cuerpo"); }
            if(has("tune")||has("afina")){ set(TUNE_ON,1); move(SPEED,-25,"autotune"); }
            if(has("compr")||has("fuerte")||has("pegada")){ set(COMP_ON,1); move(THRESH,-5,"compresion"); }
            if(has("ancha")||has("ancho")||has("stereo")||has("estereo")){ set(ST_ON,1); move(WIDTH,.2f,"anchura"); }
            if(has("satur")||has("calid")||has("sucia")){ set(SAT_ON,1); move(DRIVE,.15f,"saturacion"); }
            if(has("presen")||has("delante")){ set(EQ1_ON,1); move(PRES,2,"presencia"); }
            if(has("volumen")) move(OUT,3,"volumen");
            if(has("molest")||has("chilla")||has("estrid")||has("smoothie")){ set(SOOTHE_ON,1); k=1; move(SOOTHE_AMT,.2f,"Smoothie"); }
            if(has(" eses")||has("siseo")){ set(DS_ON,1); k=1; move(DS_AMT,.2f,"de-esser"); } }
        if(who.isNotEmpty()) return "Hecho: estilo "+who+(done.isEmpty()?String():" + "+done.joinIntoString(", "));
        if(t.contains("como ")) return "Ese artista no esta. Mira la lista de abajo.";
        return done.isEmpty()?String("Prueba: mas brillo, menos graves, mas autotune"):"Cambiado: "+done.joinIntoString(", "); }
    AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const String getName() const override { return "FX-SALT"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int,const String&) override {}
    void getStateInformation(MemoryBlock& m) override { if(auto x=state.copyState().createXml()) copyXmlToBinary(*x,m); }
    void setStateInformation(const void* d,int s) override { if(auto x=getXmlFromBinary(d,s)){ auto t=ValueTree::fromXml(*x); bool old=!t.getChildWithProperty("id","cmode").isValid(); state.replaceState(t);
            // proyectos guardados con la version anterior: mantienen su compresor
            if(old) set(CMODE,0); } }
};

#include "editor.h"
AudioProcessorEditor* Proc::createEditor(){ return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new Proc(); }
