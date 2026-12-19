#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <string>
#include <vector>
#include <complex>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <thread>
#include <atomic>
#include <memory>

namespace {
enum { ID_BACK=2001, ID_LANGUAGE=2002, ID_ITERATIONS=2003, ID_GENERATE=2004, ID_ZOOM_TIMER=3001 };
constexpr UINT WM_RENDER_DONE=WM_APP+41;
HWND g_back{},g_language{},g_iterations{},g_iterationLabel{},g_generate{},g_status{};
bool g_russian=true,g_detail=false;
int g_selected=0,g_scroll=0,g_maxIterations=350;
double g_cx=-0.5,g_cy=0,g_scale=3.2;
double g_zoomStart=3.2,g_zoomTarget=3.2,g_zoomVisual=3.2;ULONGLONG g_zoomStarted=0;bool g_zoomAnimating=false;
std::vector<std::wstring> g_names;
HDC g_fractalDC{}; HBITMAP g_fractalBitmap{}; int g_fw=620,g_fh=375;
std::vector<DWORD> g_pixels;
struct RenderResult { unsigned long long generation; std::vector<DWORD> pixels; };
std::shared_ptr<std::atomic<bool>> g_renderCancel;
std::atomic<unsigned long long> g_renderGeneration{0};
std::wstring tr(const wchar_t* en,const wchar_t* ru){return g_russian?ru:en;}
void initNames(){
 const wchar_t* a[]={
 L"Mandelbrot",L"Julia",L"Burning Ship",L"Tricorn",L"Celtic",L"Buffalo",L"Perpendicular",L"Burning Ship Julia",L"Nova",L"Phoenix",
 L"Multibrot 3",L"Multibrot 4",L"Multibrot 5",L"Multibrot 6",L"Multibrot 7",L"Multibrot 8",L"Julia 2",L"Julia 3",L"Julia 4",L"Julia 5",
 L"Julia 6",L"Julia 7",L"Julia 8",L"Julia 9",L"Tricorn Julia",L"Celtic Julia",L"Buffalo Julia",L"Perpendicular Julia",L"Ship 2",L"Ship 3",
 L"Ship 4",L"Ship 5",L"Burning Ship Power 6",L"Burning Ship Power 7",L"Burning Ship Power 8",L"Burning Ship Power 9",L"Multibrot 9",L"Multibrot 10",L"Multibrot 11",L"Multibrot 12",
 L"Multibrot 13",L"Multibrot 14",L"Multibrot 15",L"Multibrot 16",L"Julia 10",L"Julia 11",L"Julia 12",L"Julia 13",L"Julia 14",L"Julia 15",
 L"Julia 16",L"Julia 17",L"Orbit Trap",L"Spider",L"Man O War",L"Heart",L"Douady Rabbit",L"Siegel Disk",L"San Marco",L"Airplane",
 L"Elephant Valley",L"Triple Spiral",L"Circle",L"Four Corners",L"Star",L"Cross",L"Spiral",L"Dragon",L"Feather",L"Lightning",
 L"Galaxy",L"Coral",L"Snowflake",L"Fern",L"Tree",L"Sierpinski Triangle",L"Sierpinski Carpet",L"Menger Sponge",L"Koch Curve",L"Koch Snowflake",
 L"Cantor Set",L"Vicsek",L"Hilbert Curve",L"Peano Curve",L"Levy C Curve",L"Dragon Curve",L"T-Square",L"Apollonian Gasket",L"Barnsley Fern",L"Fractal Flame",
 L"IFS Fractal",L"Random Tree",L"Quaternion Julia",L"3D Mandelbulb",L"3D Mandelbox",L"3D Menger Sponge",L"3D Sierpinski",L"3D Apollonian",L"3D Quaternion Julia",L"3D Hybrid",L"3D Quaternion Slice"};
 for(auto n:a)g_names.emplace_back(n);
}
DWORD palette(int i,int maxIterations){if(i>=maxIterations)return RGB(5,7,17);double t=(double)i/maxIterations;return RGB((int)(9*(1-t)*t*t*t*255),(int)(15*(1-t)*(1-t)*t*t*255),(int)(8.5*(1-t)*(1-t)*(1-t)*t*255));}
int fractalIter(double x,double y,int selected,int maxIterations,const std::atomic<bool>& cancel){
 std::complex<double> z(0,0),c(x,y);if(selected==1){z=c;c={-.745,.186};}
 int p=2+(selected%7);
 for(int i=0;i<maxIterations;i++){if((i&31)==0&&cancel.load(std::memory_order_relaxed))return maxIterations;double a=z.real(),b=z.imag();if(selected==2||selected==28||selected==29){a=abs(a);b=abs(b);}if(selected==3)b=-b;z=pow(std::complex<double>(a,b),p)+c;if(norm(z)>256)return i;}return maxIterations;
}
void makeFractal(HWND hwnd){
 if(g_renderCancel)g_renderCancel->store(true,std::memory_order_relaxed);
 auto cancel=std::make_shared<std::atomic<bool>>(false);g_renderCancel=cancel;
 const auto generation=++g_renderGeneration;
 const int width=g_fw,height=g_fh,selected=g_selected,maxIterations=g_maxIterations;
 const double cx=g_cx,cy=g_cy,scale=g_scale;
 std::thread([hwnd,cancel,generation,width,height,selected,maxIterations,cx,cy,scale](){
  auto result=new RenderResult();result->generation=generation;result->pixels.resize((size_t)width*height);
  const double aspect=(double)width/height;
  for(int y=0;y<height;y++){if(cancel->load(std::memory_order_relaxed)){delete result;return;}
   for(int x=0;x<width;x++){double re=cx+((double)x/width-.5)*scale*aspect,im=cy+((double)y/height-.5)*scale;result->pixels[(size_t)y*width+x]=palette(fractalIter(re,im,selected,maxIterations,*cancel),maxIterations);}
  }
  if(cancel->load(std::memory_order_relaxed)||generation!=g_renderGeneration.load()){delete result;return;}
  if(!PostMessageW(hwnd,WM_RENDER_DONE,0,(LPARAM)result))delete result;
 }).detach();
}
void presentFractal(const RenderResult* result){
 if(!result||!g_fractalDC)return;g_pixels=result->pixels;
 BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=g_fw;bi.bmiHeader.biHeight=-g_fh;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 StretchDIBits(g_fractalDC,0,0,g_fw,g_fh,0,0,g_fw,g_fh,g_pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
}
void startZoom(HWND w,double factor){
 ULONGLONG now=GetTickCount64();
 if(g_zoomAnimating){
  double t=std::min(1.0,(now-g_zoomStarted)/180.0);double e=t*t*(3.0-2.0*t);
  g_zoomVisual=g_zoomStart*pow(g_zoomTarget/g_zoomStart,e);
  g_zoomStart=g_zoomVisual;
 }else g_zoomStart=g_scale;
 g_zoomTarget=std::clamp(g_zoomTarget*factor,1e-12,1e12);
 g_zoomStarted=now;g_zoomAnimating=true;SetTimer(w,ID_ZOOM_TIMER,16,nullptr);
}
void paintZoomPreview(HDC dc){
 HBRUSH black=CreateSolidBrush(RGB(0,0,0));RECT r{24,90,24+g_fw,90+g_fh};FillRect(dc,&r,black);DeleteObject(black);
 if(!g_fractalDC)return;
 double ratio=g_zoomVisual/g_scale;SetStretchBltMode(dc,HALFTONE);
 if(ratio<1.0){
  int sw=std::max(1,(int)(g_fw*ratio)),sh=std::max(1,(int)(g_fh*ratio));
  int sx=(g_fw-sw)/2,sy=(g_fh-sh)/2;
  StretchBlt(dc,24,90,g_fw,g_fh,g_fractalDC,sx,sy,sw,sh,SRCCOPY);
 }else{
  int dw=std::max(1,(int)(g_fw/ratio)),dh=std::max(1,(int)(g_fh/ratio));
  StretchBlt(dc,24+(g_fw-dw)/2,90+(g_fh-dh)/2,dw,dh,g_fractalDC,0,0,g_fw,g_fh,SRCCOPY);
 }
}
void showDetail(HWND w,bool detail){
 g_detail=detail;ShowWindow(g_back,detail?SW_SHOW:SW_HIDE);ShowWindow(g_iterations,detail?SW_SHOW:SW_HIDE);ShowWindow(g_iterationLabel,detail?SW_SHOW:SW_HIDE);ShowWindow(g_generate,detail?SW_SHOW:SW_HIDE);ShowWindow(g_status,detail?SW_SHOW:SW_HIDE);
 InvalidateRect(w,nullptr,TRUE);
}
void applyLanguage(){
 SetWindowTextW(g_back,tr(L"Back to gallery",L"Назад в галерею").c_str());
 SetWindowTextW(g_iterationLabel,tr(L"Iterations",L"Количество итераций").c_str());
 SetWindowTextW(g_generate,tr(L"Generate",L"Сгенерировать").c_str());
 SetWindowTextW(g_status,tr(L"Ready",L"Готово").c_str());
}
void drawThumb(HDC dc,int x,int y,int w,int h,int idx){
 HBRUSH bg=CreateSolidBrush(RGB(7,9,18));RECT r{x,y,x+w,y+h};FillRect(dc,&r,bg);DeleteObject(bg);
 HPEN pen=CreatePen(PS_SOLID,1,RGB(35,55,80));HGDIOBJ old=SelectObject(dc,pen);
 HBRUSH blue=CreateSolidBrush(RGB(20+(idx*17)%45,105+(idx*13)%100,220));HGDIOBJ ob=SelectObject(dc,blue);
 if(idx==77||idx>=93){for(int yy=0;yy<3;yy++)for(int xx=0;xx<3;xx++)if((xx==1&&yy==1)||((idx+xx+yy)%4==0))Rectangle(dc,x+w/2-42+xx*28,y+h/2-42+yy*28,x+w/2-16+xx*28,y+h/2-16+yy*28);}
 else {Ellipse(dc,x+w/2-48,y+h/2-35,x+w/2+48,y+h/2+35);Ellipse(dc,x+w/2-78,y+h/2-12,x+w/2-38,y+h/2+12);for(int k=0;k<8;k++){int px=x+w/2+(int)(58*cos(k*3.14159/4)),py=y+h/2+(int)(43*sin(k*3.14159/4));Ellipse(dc,px-7,py-7,px+7,py+7);}}
 SelectObject(dc,ob);DeleteObject(blue);SelectObject(dc,old);DeleteObject(pen);
}
LRESULT CALLBACK WndProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
 switch(m){
 case WM_CREATE:{
  initNames();HFONT f=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
  g_back=CreateWindowW(L"BUTTON",L"Back to gallery",WS_CHILD|WS_VISIBLE,24,24,150,34,w,(HMENU)ID_BACK,nullptr,nullptr);
  g_language=CreateWindowW(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_CHILD|WS_VISIBLE,1040,24,150,100,w,(HMENU)ID_LANGUAGE,nullptr,nullptr);
  SendMessageW(g_language,CB_ADDSTRING,0,(LPARAM)L"Русский");SendMessageW(g_language,CB_ADDSTRING,0,(LPARAM)L"English");SendMessageW(g_language,CB_SETCURSEL,0,0);
  g_iterationLabel=CreateWindowW(L"STATIC",L"Количество итераций",WS_CHILD,720,110,250,28,w,nullptr,nullptr,nullptr);
  g_iterations=CreateWindowW(L"EDIT",L"350",WS_CHILD|WS_BORDER|ES_NUMBER,720,145,220,36,w,(HMENU)ID_ITERATIONS,nullptr,nullptr);
  g_generate=CreateWindowW(L"BUTTON",L"Сгенерировать",WS_CHILD,900,440,260,60,w,(HMENU)ID_GENERATE,nullptr,nullptr);
  g_status=CreateWindowW(L"STATIC",L"Готово",WS_CHILD,720,510,400,30,w,nullptr,nullptr,nullptr);
  HDC dc=GetDC(w);g_fractalDC=CreateCompatibleDC(dc);g_fractalBitmap=CreateCompatibleBitmap(dc,g_fw,g_fh);SelectObject(g_fractalDC,g_fractalBitmap);ReleaseDC(w,dc);
  for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))SendMessageW(c,WM_SETFONT,(WPARAM)f,TRUE);
  makeFractal(w);applyLanguage();showDetail(w,false);return 0;}
 case WM_COMMAND:
  if(LOWORD(wp)==ID_BACK){showDetail(w,false);return 0;}
  if(LOWORD(wp)==ID_LANGUAGE&&HIWORD(wp)==CBN_SELCHANGE){g_russian=SendMessageW(g_language,CB_GETCURSEL,0,0)==0;applyLanguage();InvalidateRect(w,nullptr,TRUE);return 0;}
  if(LOWORD(wp)==ID_GENERATE){wchar_t b[32]{};GetWindowTextW(g_iterations,b,32);g_maxIterations=std::clamp(_wtoi(b),50,5000);makeFractal(w);InvalidateRect(w,nullptr,FALSE);return 0;}
  return 0;
 case WM_LBUTTONDOWN:
  if(!g_detail){int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp)+g_scroll;int col=(x-24)/270,row=(y-80)/220;if(x>=24&&col>=0&&col<4&&row>=0){int idx=row*4+col;if(idx<(int)g_names.size()){g_selected=idx;g_cx=-.5;g_cy=0;g_scale=3.2;makeFractal(w);showDetail(w,true);}}}return 0;
 case WM_MOUSEWHEEL:
  if(!g_detail){g_scroll-=GET_WHEEL_DELTA_WPARAM(wp)/120*70;g_scroll=std::clamp(g_scroll,0,((int)g_names.size()+3)/4*220-500);InvalidateRect(w,nullptr,TRUE);}
  else {startZoom(w,GET_WHEEL_DELTA_WPARAM(wp)>0?.8:1.25);InvalidateRect(w,nullptr,FALSE);}return 0;
 case WM_RENDER_DONE:{auto result=(RenderResult*)lp;if(result){if(result->generation==g_renderGeneration.load()){presentFractal(result);InvalidateRect(w,nullptr,FALSE);}delete result;}return 0;}
 case WM_TIMER:
  if(wp==ID_ZOOM_TIMER&&g_zoomAnimating){
   ULONGLONG now=GetTickCount64();double t=std::min(1.0,(now-g_zoomStarted)/180.0);double e=t*t*(3.0-2.0*t);
   g_zoomVisual=g_zoomStart*pow(g_zoomTarget/g_zoomStart,e);
   if(t>=1.0){KillTimer(w,ID_ZOOM_TIMER);g_zoomAnimating=false;g_scale=g_zoomTarget;g_zoomVisual=g_scale;makeFractal(w);}
   InvalidateRect(w,nullptr,FALSE);return 0;
  }return 0;
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT rc;GetClientRect(w,&rc);
  if(!g_detail){
   SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(20,20,20));
   for(int i=0;i<(int)g_names.size();i++){int col=i%4,row=i/4;int x=24+col*270,y=80+row*220-g_scroll;if(y<-190||y>rc.bottom)continue;
    drawThumb(dc,x,y,240,150,i);RECT t{x,y+158,x+245,y+184};DrawTextW(dc,g_names[i].c_str(),-1,&t,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
    std::wstring sub=(i==0?tr(L"An infinite set with a complex boundary",L"Бесконечное множество со сложной границей"):i==77?tr(L"A 3D fractal made from repeating cubes",L"3D-фрактал из повторяющихся кубов"):tr(L"Explore this fractal",L"Открыть этот фрактал"));
    RECT s{x,y+184,x+245,y+204};SetTextColor(dc,RGB(95,95,95));DrawTextW(dc,sub.c_str(),-1,&s,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);SetTextColor(dc,RGB(20,20,20));
   }
  }else{
   if(g_zoomAnimating)paintZoomPreview(dc);else BitBlt(dc,24,90,g_fw,g_fh,g_fractalDC,0,0,SRCCOPY);
   SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(15,15,15));HFONT big=CreateFontW(28,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");HGDIOBJ old=SelectObject(dc,big);
   RECT title{24,480,650,530};DrawTextW(dc,g_names[g_selected].c_str(),-1,&title,DT_LEFT|DT_SINGLELINE);SelectObject(dc,old);DeleteObject(big);
   std::wstring note=(g_selected>=93?tr(L"3D preview mode: volumetric renderer is planned.",L"Режим 3D: объёмный рендерер будет добавлен позже."):tr(L"Scroll the mouse wheel over the preview to zoom.",L"Колесо мыши над изображением изменяет масштаб."));
   RECT nr{24,535,680,570};DrawTextW(dc,note.c_str(),-1,&nr,DT_LEFT|DT_WORDBREAK);
  }
  EndPaint(w,&ps);return 0;}
 case WM_DESTROY:if(g_renderCancel)g_renderCancel->store(true,std::memory_order_relaxed);++g_renderGeneration;KillTimer(w,ID_ZOOM_TIMER);if(g_fractalBitmap)DeleteObject(g_fractalBitmap);if(g_fractalDC)DeleteDC(g_fractalDC);PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(w,m,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,PWSTR,int show){
 WNDCLASSW wc{};wc.lpfnWndProc=WndProc;wc.hInstance=h;wc.lpszClassName=L"FractalGeneratorPlus";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassW(&wc);
 HWND w=CreateWindowW(wc.lpszClassName,L"Fractal Generator+",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,1240,720,nullptr,nullptr,h,nullptr);if(!w)return 1;
 ShowWindow(w,show);UpdateWindow(w);MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return (int)msg.wParam;
}