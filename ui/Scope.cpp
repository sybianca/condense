#include "Scope.h"
#include "Processor.h"

namespace condense {
namespace {
const juce::Colour blue(0xff92cce9), orange(0xffffa45f), grid(0xff363b3e), muted(0xffb4b9bb), white(0xffecedea);
constexpr float top=43, bottom=210, left=54, right=598, height=bottom-top;
float levelY(float v) { return top - juce::jlimit(-60.f,0.f,v)*height/60; }
bool inPlot(juce::Point<float> pt) {
    return pt.x>=left-10 && pt.x<=right && pt.y>=top-5 && pt.y<=bottom+5;
}
}
Scope::Scope(Processor& p): processor(p) { startTimerHz(30); }
Scope::~Scope() { stopTimer(); endGesture(); }
void Scope::timerCallback() {
    Meter m;
    for(int n=0;n<1024 && processor.popMeter(m);++n) {
        latest=m;
        if(!frozen) {
            history[cursor]=m;
            cursor=(cursor+1)%history.size();
        }
    }
    repaint();
}
void Scope::mouseMove(const juce::MouseEvent& e) {
    setMouseCursor(inPlot(e.position)?juce::MouseCursor::UpDownResizeCursor:juce::MouseCursor::NormalCursor);
}
void Scope::mouseDown(const juce::MouseEvent& e) {
    if(!inPlot(e.position) || e.getNumberOfClicks()>1) return;
    dragging=true;
    processor.state.getParameter("threshold")->beginChangeGesture();
    mouseDrag(e);
}
void Scope::mouseDrag(const juce::MouseEvent& e) {
    if(dragging) processor.state.getParameter("threshold")->setValueNotifyingHost(
        juce::jlimit(0.f,1.f,(bottom-e.position.y)/height));
}
void Scope::endGesture() {
    if(dragging) processor.state.getParameter("threshold")->endChangeGesture();
    dragging=false;
}
void Scope::mouseUp(const juce::MouseEvent&) { endGesture(); }
void Scope::mouseDoubleClick(const juce::MouseEvent& e) {
    if(!inPlot(e.position)) return;
    auto* t=processor.state.getParameter("threshold");
    t->beginChangeGesture(); t->setValueNotifyingHost(t->getDefaultValue()); t->endChangeGesture();
}
void Scope::paint(juce::Graphics& g) {
    const auto p=processor.params();
    g.fillAll(juce::Colour(0xff191c1e));
    auto text=[&](juce::String s,int x,int y,int w,juce::Colour c,int align=juce::Justification::centred,float size=11.f){
        g.setColour(c); g.setFont(size); g.drawText(s,x,y,w,16,align,false);
    };
    constexpr int L=juce::Justification::centredLeft,R=juce::Justification::centredRight;
    text("HISTORY",54,7,100,white,L,13);
    text("Detector  (dB)",54,22,150,blue,L);
    text(p.external?"EXTERNAL DETECTOR":"INTERNAL DETECTOR",380,7,218,blue,R);
    text("Gain reduction  (dB)",410,22,188,orange,R);
    text("TRANSFER",663,7,90,white,L,13);
    text("In / Out  (dB)",753,7,78,muted,R);
    for(int i=0;i<4;i++) {
        const auto y=levelY(-20.f*i);
        g.setColour(grid); g.drawHorizontalLine(juce::roundToInt(y),left,right);
        g.drawHorizontalLine(juce::roundToInt(y),663,830);
        g.drawVerticalLine(663+juce::roundToInt(i*height/3),top,bottom);
        text(juce::String(-20*i),9,int(y)-8,37,muted,R);
        text(juce::String(-60+20*i),646+juce::roundToInt(i*height/3),214,34,muted);
    }
    for(int i=0;i<5;i++){
        const int x=54+i*136;
        g.setColour(grid);g.drawVerticalLine(x,top,bottom);
        text(i==4?"now":juce::String(4-i)+" s",x-20,214,40,muted);
    }
    float scale=6;
    for(const auto& m:history) scale=std::max(scale,3.f*std::ceil(m.gr/3.f));
    text("0",601,35,28,orange);
    text("-"+juce::String(scale,0),601,202,28,orange);
    juce::Path detector,gr,curve;
    for(size_t i=0;i<history.size();i++) {
        const auto& m=history[(cursor+i)%history.size()];
        const float x=left+(right-left)*float(i)/399;
        const float y=levelY(m.det), r=top+height*m.gr/scale;
        if(i==0){ detector.startNewSubPath(x,y);gr.startNewSubPath(x,r); }
        else { detector.lineTo(x,y);gr.lineTo(x,r); }
    }
    const float y=levelY(p.threshold),tx=663+height*(1+p.threshold/60);
    g.setColour(grid);g.drawLine(663,bottom,830,top);
    g.setColour(blue);g.strokePath(detector,juce::PathStrokeType(1.5f));
    g.setColour(orange);g.strokePath(gr,juce::PathStrokeType(1.7f));
    const float dashes[]={5,4};
    g.setColour(white);g.drawDashedLine({left,y,right,y},dashes,2);
    g.drawDashedLine({tx,top,tx,bottom},dashes,2);
    const int labelY=juce::jlimit(44,193,int(y)-17);
    g.setColour(juce::Colour(0xe6191c1e));g.fillRect(499,labelY,99,16);
    text("THR "+juce::String(p.threshold,1)+" dB",500,labelY,94,white,R);
    curve.startNewSubPath(663,bottom);
    for(int i=1;i<=200;i++){
        const float db=-60+0.3f*i;
        curve.lineTo(663+height*i/200,levelY(db-(p.bypass?0:reduction(p,db))));
    }
    g.setColour(blue);g.strokePath(curve,juce::PathStrokeType(2));
    g.setColour(grid);g.drawVerticalLine(850,10,242);
    const float v[]={latest.input,latest.gr,latest.out};
    const char* names[]={"In","GR","Out"};
    for(int i=0;i<3;i++){
        const int x=875+i*45;
        const auto c=i==1?orange:blue;
        text(names[i],x-21,10,42,c,juce::Justification::centred,13);
        g.setColour(grid);g.fillRect(float(x-5),top,10.f,height);
        const float h=height*juce::jlimit(0.f,1.f,i==1?v[i]/24:1+v[i]/60);
        g.setColour(c);g.fillRect(float(x-5),i==1?top:bottom-h,10.f,h);
        text(v[i]<=-90?"-inf":juce::String(v[i],1),x-22,216,44,c,juce::Justification::centred,13);
    }
}
}
