#pragma once
#include <cmath>
#include <vector>
#include <algorithm>

enum P { TUNE_ON,KEY,SCALE,SPEED, DS_ON,DS_AMT, EQ1_ON,LOWCUT,MUD,PRES, COMP_ON,THRESH,RATIO,MAKEUP,
         SAT_ON,DRIVE, BRI_ON,BRIGHT, EQ2_ON,BODY,MID,AIR, ST_ON,WIDTH, OUT, SOOTHE_ON,SOOTHE_AMT,TUNE_AMT,
         FBODY,FMUD,FMID,FPRES,FBRI,FAIR,QMUD,QMID,QPRES, CMODE,SMODE, HUMAN,FLEX,
         NOTE0, NUM=NOTE0+12 };

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    float run(float x){ double y=b0*x+z1; z1=b1*x-a1*y+z2; z2=b2*x-a2*y; return (float)y; }
    void set(double B0,double B1,double B2,double A0,double A1,double A2){b0=B0/A0;b1=B1/A0;b2=B2/A0;a1=A1/A0;a2=A2/A0;}
    float mag(double f,double sr) const { double w=6.283185307*f/sr,c1=cos(w),c2=cos(2*w),s1=sin(w),s2=sin(2*w);
        return (float)(10*log10((pow(b0+b1*c1+b2*c2,2)+pow(b1*s1+b2*s2,2))/(pow(1+a1*c1+a2*c2,2)+pow(a1*s1+a2*s2,2))+1e-12)); }
    // type: 0 highpass, 1 peak, 2 highshelf, 3 lowshelf
    void design(int type,double sr,double f,double db,double q=0.8){
        double w=6.283185307*std::min(f,sr*0.45)/sr,c=cos(w),al=sin(w)/(2*q),A=pow(10,db/40),s=2*sqrt(A)*al;
        if(type==0) set((1+c)/2,-(1+c),(1+c)/2,1+al,-2*c,1-al);
        else if(type==1) set(1+al*A,-2*c,1-al*A,1+al/A,-2*c,1-al/A);
        else { double k=type==2?1:-1;
            set(A*((A+1)+k*(A-1)*c+s),-2*k*A*((A-1)+k*(A+1)*c),A*((A+1)+k*(A-1)*c-s),
                (A+1)-k*(A-1)*c+s,2*k*((A-1)-k*(A+1)*c),(A+1)-k*(A-1)*c-s); }
    }
};

struct Smoother { // suavizador dinamico de resonancias
    static const int B=24; Biquad bp[B]; float env[B]={},g[B]={},red[B]={}; int c=0;
    void prepare(double sr){ for(int i=0;i<B;i++){ double f=200*pow(60.0,i/23.0),w=6.283185307*std::min(f,sr*0.45)/sr,al=sin(w)/12;
        bp[i]=Biquad(); bp[i].set(al,0,-al,1+al,-2*cos(w),1-al); env[i]=g[i]=red[i]=0; } }
    float run(float x,float amt){ for(int i=0;i<B;i++){ float y=bp[i].run(x); env[i]+=(fabsf(y)-env[i])*0.005f; x-=y*g[i]; }
        if(++c>=32){ c=0; for(int i=0;i<B;i++){ float s=0; int n=0; for(int j=std::max(0,i-3);j<=std::min(B-1,i+3);j++) if(j!=i){s+=env[j];n++;}
            float r=env[i]/(s/n+1e-6f), want=(r>1.3f&&env[i]>0.002f)?amt*std::min(0.85f,(1-1.3f/r)*1.6f):0;
            g[i]+=(want-g[i])*0.2f; red[i]=g[i]; } }
        return x; }
};

struct Chain {
    Smoother sm; float level=0;
    double sr=48000; float p[NUM]={};
    Biquad hp,mud,pres,sib,bri,body,mid,air;
    std::vector<float> in,dl,wide; int w=0,ww=0,count=0;
    float f0=0,ratio=1,phase=0,env=0,senv=0;
    float slow=0,gr=0,dess=0,dcx=0,dcy=0,held=0; int lastNote=-999; // nuevo: opto, medidores, humanizar

    void prepare(double s){ sr=s; in.assign(2048,0); dl.assign((size_t)(sr*0.1),0); wide.assign((size_t)(sr*0.03),0);
        for(auto* b:{&hp,&mud,&pres,&sib,&bri,&body,&mid,&air}) *b=Biquad(); w=ww=count=0; f0=env=senv=phase=0; ratio=1; slow=gr=dess=dcx=dcy=held=0; lastNote=-999; sm.prepare(s); }

    void update(){ hp.design(0,sr,p[LOWCUT],0); mud.design(1,sr,p[FMUD],p[MUD],p[QMUD]); pres.design(1,sr,p[FPRES],p[PRES],p[QPRES]);
        sib.design(0,sr,5500,0); bri.design(2,sr,p[FBRI],p[BRIGHT]); body.design(3,sr,p[FBODY],p[BODY]);
        mid.design(1,sr,p[FMID],p[MID],p[QMID]); air.design(2,sr,p[FAIR],p[AIR]); }

    void detect(){ // YIN
        const int N=1024; int lo=(int)(sr/800), hi=std::min((int)(sr/80),2047-N); double sum=0; f0=0; float prev=1; bool dip=false;
        static thread_local std::vector<float> x; x.resize(2048);
        for(int i=0;i<2048;i++) x[i]=in[(count+i)&2047];
        for(int t=1;t<=hi;t++){ double d=0; for(int i=0;i<N;i++){ float e=x[2047-i]-x[2047-i-t]; d+=e*e; }
            sum+=d; float n=sum>1e-9?(float)(d*t/sum):1;
            if(dip && n>prev){ f0=(float)(sr/(t-1)); return; }
            dip = t>lo && n<0.15f; prev=n; }
    }

    // nota permitida: la escala, salvo lo que cambies a mano en el teclado (0 auto, 1 si, 2 no)
    static bool allowed(const float* p,int pc){ static const int sc[3]={0xFFF,0xAB5,0x5AD};
        int o=(int)p[NOTE0+pc]; if(o) return o==1;
        return sc[(int)p[SCALE]]>>((pc-(int)p[KEY]+12)%12)&1; }

    float target(float f){
        float note=69+12*log2f(f/440); int best=-999; float bd=99;
        for(int n=(int)note-6;n<=(int)note+7;n++)
            if(allowed(p,(n%12+12)%12) && fabsf(n-note)<bd){bd=fabsf(n-note);best=n;}
        if(best==-999) return f;
        return 440*powf(2,(best-69)/12.f); }

    float tap(float d){ int n=(int)dl.size(); float r=w-d; while(r<0) r+=n; int i=(int)r; float f=r-i;
        return dl[i%n]*(1-f)+dl[(i+1)%n]*f; }

    float tune(float x){
        in[count&2047]=x; dl[w]=x; count=(count+1)&0xFFFFFF;
        if((count&511)==0) detect();
        float goal=1, slower=1;
        if(f0>0){ float t=target(f0), amt=p[TUNE_AMT];
            if(p[FLEX]>0){ float dist=fabsf(12*log2f(f0/t)), lim=1.2f-p[FLEX]*1.05f; // flex: respeta lo que cae lejos de la nota
                if(dist>lim) amt*=std::max(0.f,1-(dist-lim)*4); }
            goal=powf(t/f0,amt);
            if(p[HUMAN]>0){ int n=(int)lroundf(69+12*log2f(t/440)); held=n==lastNote?held+1:0; lastNote=n;
                if(held>(float)sr*0.2f) slower=1+p[HUMAN]*8; } } // humanizar: notas largas mas sueltas
        float k=1-expf(-1.f/(float)(sr*(0.001+p[SPEED]*0.001)*slower));
        ratio+=(goal-ratio)*k;
        float W=(float)sr*0.03f; phase+=(1-ratio)/W; phase-=floorf(phase);
        float ph2=phase+0.5f; ph2-=floorf(ph2);
        float g=sinf(3.14159265f*phase); g*=g;
        float y=tap(2+phase*W)*g+tap(2+ph2*W)*(1-g);
        w=(w+1)%(int)dl.size(); return y; }

    // modo 0 limpio (el de siempre), 1 opto (suave, suelta en dos tiempos), 2 solido (mas agarre)
    float compress(float x,float att,float rel){
        int m=(int)p[CMODE]; float a=fabsf(x), det, ratio_=p[RATIO], knee=0;
        if(m==1){ att=coef(0.010f); rel=coef(0.060f); ratio_=3.5f; knee=10; }
        if(m==2){ att=coef(0.003f); rel=coef(0.300f); ratio_=4.5f; knee=4; }
        env=a+(env-a)*(a>env?att:rel); det=env;
        if(m==1){ slow=env+(slow-env)*(env>slow?coef(0.3f):coef(1.5f)); det=std::max(env,slow); }
        float over=20*log10f(det+1e-9f)-p[THRESH], r=0;
        if(knee>0 && fabsf(over)<knee*0.5f) r=(over+knee*0.5f)*(over+knee*0.5f)/(2*knee)*(1-1/ratio_);
        else if(over>0) r=over*(1-1/ratio_);
        gr=r; return x*powf(10,(p[MAKEUP]-r)/20); }
    float coef(float seconds) const { return expf(-1.f/(float)(sr*seconds)); }

    // modo 0 cinta (el de siempre), 1 valvula (asimetrica), 2 transistor (mas duro)
    static float shape(float x,float drive,int m){
        float d=1+drive*6, y;
        if(m==1) y=(tanhf(x*d+0.25f)-tanhf(0.25f))/tanhf(d);
        else if(m==2){ float u=x*d, v=u*u, w=d*d; y=(u/sqrtf(sqrtf(1+v*v)))/(d/sqrtf(sqrtf(1+w*w))); }
        else y=tanhf(x*d)/tanhf(d);
        return y*(1-0.3f*drive); }
    float saturate(float x){ int m=(int)p[SMODE]; float y=shape(x,p[DRIVE],m);
        if(m==1){ float o=y-dcx+0.999f*dcy; dcx=y; dcy=o; return o; } // quita la continua
        return y; }

    void process(float* L,float* R,int n){
        update();
        float att=expf(-1.f/(float)(sr*0.005)), rel=expf(-1.f/(float)(sr*0.12));
        for(int i=0;i<n;i++){
            float x=R?0.5f*(L[i]+R[i]):L[i];
            if(p[TUNE_ON]>0.5f) x=tune(x);
            if(p[EQ1_ON]>0.5f) x=pres.run(mud.run(hp.run(x)));
            if(p[SOOTHE_ON]>0.5f) x=sm.run(x,p[SOOTHE_AMT]);
            if(p[DS_ON]>0.5f){ float h=sib.run(x), a=fabsf(h); senv=a>senv?a:senv*rel;
                float over=senv>0.05f?1-0.05f/senv:0; x-=h*over*p[DS_AMT]; dess=std::max(over*p[DS_AMT],dess*0.9995f); } else dess=0;
            if(p[COMP_ON]>0.5f) x=compress(x,att,rel); else gr=0;
            if(p[SAT_ON]>0.5f) x=saturate(x);
            if(p[BRI_ON]>0.5f) x=bri.run(x);
            if(p[EQ2_ON]>0.5f) x=air.run(mid.run(body.run(x)));
            x*=powf(10,p[OUT]/20);
            wide[ww]=x; int N=(int)wide.size(); float d=wide[(ww+N-(int)(sr*0.012))%N]; ww=(ww+1)%N;
            float s=(R&&p[ST_ON]>0.5f)?d*p[WIDTH]*0.5f:0;
            level=std::max(fabsf(x),level*0.9997f); L[i]=x+s; if(R) R[i]=x-s;
        }
    }
};
