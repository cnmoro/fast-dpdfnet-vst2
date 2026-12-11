// Windowed-sinc converter for fixed-duration blocks with continuous history.
class Resampler {
    int inputSize=0, outputSize=0, taps=0;
    std::vector<int> offsets;
    std::vector<float> weights, history;
public:
    int delay=0;
    void configure(int src,int dst) {
        inputSize=src; outputSize=dst;
        delay=src==dst ? 0 : int(ceil(24.0*std::max(1.0,double(src)/dst)));
        taps=2*delay+1;
        history.assign(src+taps,0);
        offsets.resize(dst); weights.resize(dst*taps);
        if(src==dst) return;
        const double cutoff=.94*std::min(1.0,double(dst)/src);
        for(int i=0;i<dst;++i) {
            double p=double(i)*src/dst;
            offsets[i]=int(floor(p))+1;
            double sum=0;
            for(int j=0;j<taps;++j) {
                double d=j-delay-(p-floor(p));
                double win=std::abs(d)>delay ? 0 : .42+.5*cos(pi*d/delay)+.08*cos(2*pi*d/delay);
                double w=win*(fabs(d)<1e-12 ? cutoff : sin(pi*d*cutoff)/(pi*d));
                weights[i*taps+j]=float(w); sum+=w;
            }
            for(int j=0;j<taps;++j) weights[i*taps+j]/=float(sum);
        }
    }
    void reset(){std::fill(history.begin(),history.end(),0.f);}
    void run(const float* in,float* out) {
        if(inputSize==outputSize) {std::copy_n(in,inputSize,out); return;}
        std::copy_n(in,inputSize,history.begin()+taps);
        for(int i=0;i<outputSize;++i) {
            float sum=0;
            for(int j=0;j<taps;++j) sum+=weights[i*taps+j]*history[offsets[i]+j];
            out[i]=sum;
        }
        memmove(history.data(),history.data()+inputSize,taps*sizeof(float));
    }
};
