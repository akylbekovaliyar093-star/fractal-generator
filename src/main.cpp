#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <string>
#include <vector>
#include <complex>
#include <algorithm>
#include <cmath>
#include <sstream>

namespace {
constexpr int APP_W=1120, APP_H=760;
constexpr int ID_FRACTAL=1001, ID_LANGUAGE=1002, ID_ITERATIONS=1003, ID_GENERATE=1004, ID_RESET=1005;
HWND g_fractal{},g_language{},g_iterations{},g_status{},g_title{},g_iterationLabel{},g_generateButton{},g_resetButton{};
HDC g_memDC{};
int g_width=900,g_height=650,g_maxIterations=350,g_selected=0;
double g_centerX=-0.5,g_centerY=0.0,g_scale=3.2;
bool g_russian=true;
std::vector<unsigned int> g_pixels;
std::vector<std::wstring> g_names;
void addNames(){
 const wchar_t* names[]={
 L"Mandelbrot",L"Julia",L"Burning Ship",L"Tricorn",L"Celtic",L"Buffalo",L"Perpendicular",L"Burning Ship Julia",
 L"Nova",L"Phoenix",L"Multibrot 3",L"Multibrot 4",L"Multibrot 5",L"Multibrot 6",L"Multibrot 7",L"Multibrot 8",
 L"Julia 2",L"Julia 3",L"Julia 4",L"Julia 5",L"Julia 6",L"Julia 7",L"Julia 8",L"Julia 9",
 L"Tricorn Julia",L"Celtic Julia",L"Buffalo Julia",L"Perpendicular Julia",L"Ship 2",L"Ship 3",L"Ship 4",L"Ship 5",
 L"Burning Ship Power 6",L"Burning Ship Power 7",L"Burning Ship Power 8",L"Burning Ship Power 9",
 L"Multibrot 9",L"Multibrot 10",L"Multibrot 11",L"Multibrot 12",L"Multibrot 13",L"Multibrot 14",L"Multibrot 15",L"Multibrot 16",
 L"Julia 10",L"Julia 11",L"Julia 12",L"Julia 13",L"Julia 14",L"Julia 15",L"Julia 16",L"Julia 17",
 L"Orbit Trap",L"Spider",L"Man O War",L"Heart",L"Douady Rabbit",L"Siegel Disk",L"San Marco",L"Airplane",
 L"Elephant Valley",L"Triple Spiral",L"Circle",L"Four Corners",L"Star",L"Cross",L"Spiral",L"Dragon",
 L"Feather",L"Lightning",L"Galaxy",L"Coral",L"Snowflake",L"Fern",L"Tree",L"Sierpinski Triangle",
 L"Sierpinski Carpet",L"Menger Sponge",L"Koch Curve",L"Koch Snowflake",L"Cantor Set",L"Vicsek",L"Hilbert Curve",L"Peano Curve",
 L"Levy C Curve",L"Dragon Curve",L"T-Square",L"Apollonian Gasket",L"Barnsley Fern",L"Fractal Flame",L"IFS Fractal",L"Random Tree",
 L"Quaternion Julia",L"3D Mandelbulb",L"3D Mandelbox",L"3D Menger Sponge",L"3D Sierpinski",L"3D Apollonian",L"3D Quaternion Julia",L"3D Hybrid",L"3D Quaternion Slice"};
 for(auto n:names)g_names.emplace_back(n);
}
std::wstring tr(const wchar_t* en,const wchar_t* ru){return g_russian?ru:en;}
unsigned int color(int i,int maxIt){
 if(i>=maxIt)return RGB(4,6,16); double t=static_cast<double>(i)/maxIt;
 int r=static_cast<int>(9*(1-t)*t*t*t*255),g=static_cast<int>(15*(1-t)*(1-t)*t*t*255),b=static_cast<int>(8.5*(1-t)*(1-t)*(1-t)*t*255);
 return RGB(r,g,b);
}
int iterate(double x,double y,int kind,int maxIt){
 std::complex<double> z(0,0),c(x,y);
 if(kind==1||(kind>=16&&kind<=27)){z=c;c={-0.745+0.015*(kind%7),0.186-0.012*(kind%5)};}
 int power=2+(kind%7);
 for(int i=0;i<maxIt;++i){
  double a=z.real(),b=z.imag();
  if(kind==2||(kind>=28&&kind<=35)){a=std::abs(a);b=std::abs(b);}
  else if(kind==3||kind==24)b=-b;
  else if(kind==4||kind==25)a=std::abs(a);
  else if(kind==5||kind==26){a=std::abs(a);b=std::abs(b);}
  z=std::pow(std::complex<double>(a,b),power)+c;
  if(kind==9)z+=std::complex<double>(-0.5,0);
  if(std::norm(z)>256.0)return i;
 }
 return maxIt;
}
void render(){
 if(!g_memDC)return;
 BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=g_width;bmi.bmiHeader.biHeight=-g_height;
 bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
 g_pixels.resize(static_cast<size_t>(g_width)*g_height);double aspect=static_cast<double>(g_width)/g_height;
 for(int py=0;py<g_height;++py)for(int px=0;px<g_width;++px){
  double x=g_centerX+((px/static_cast<double>(g_width))-0.5)*g_scale*aspect;
  double y=g_centerY+((py/static_cast<double>(g_height))-0.5)*g_scale;
  g_pixels[static_cast<size_t>(py)*g_width+px]=color(iterate(x,y,g_selected,g_maxIterations),g_maxIterations);
 }
 StretchDIBits(g_memDC,0,0,g_width,g_height,0,0,g_width,g_height,g_pixels.data(),&bmi,DIB_RGB_COLORS,SRCCOPY);
}
void setStatus(){
 if(!g_status)return;std::wostringstream s;s<<tr(L"Ready",L"Готово")<<L" | "<<(g_selected+1)<<L"/101 | "<<tr(L"Zoom: ",L"Приближение: ")<<(3.2/g_scale)<<L"x";
 SetWindowTextW(g_status,s.str().c_str());
}
void applyLanguage(){
 SetWindowTextW(g_title,tr(L"Fractal Generator+",L"Генератор фракталов+").c_str());
 SetWindowTextW(g_iterationLabel,tr(L"Iterations:",L"Итерации:").c_str());
 SetWindowTextW(g_generateButton,tr(L"Generate",L"Создать").c_str());
 SetWindowTextW(g_resetButton,tr(L"Reset zoom",L"Сбросить масштаб").c_str());
 SendMessageW(g_language,CB_SETCURSEL,g_russian?0:1,0);
 setStatus();
}
void generate(){
 wchar_t buf[32]{};GetWindowTextW(g_iterations,buf,32);int n=_wtoi(buf);if(n<50)n=50;if(n>5000)n=5000;g_maxIterations=n;
 g_selected=static_cast<int>(SendMessageW(g_fractal,CB_GETCURSEL,0,0));if(g_selected<0)g_selected=0;
 render();setStatus();InvalidateRect(GetParent(g_fractal),nullptr,FALSE);
}
LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
 switch(msg){
 case WM_CREATE:{
  addNames();HFONT font=static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
  g_title=CreateWindowW(L"STATIC",L"Fractal Generator+",WS_CHILD|WS_VISIBLE,18,12,300,32,hwnd,nullptr,nullptr,nullptr);
  g_fractal=CreateWindowW(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_CHILD|WS_VISIBLE|WS_VSCROLL,18,52,250,300,hwnd,(HMENU)ID_FRACTAL,nullptr,nullptr);
  for(auto& n:g_names)SendMessageW(g_fractal,CB_ADDSTRING,0,(LPARAM)n.c_str());SendMessageW(g_fractal,CB_SETCURSEL,0,0);
  g_language=CreateWindowW(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_CHILD|WS_VISIBLE,280,52,140,120,hwnd,(HMENU)ID_LANGUAGE,nullptr,nullptr);
  SendMessageW(g_language,CB_ADDSTRING,0,(LPARAM)L"Русский");SendMessageW(g_language,CB_ADDSTRING,0,(LPARAM)L"English");SendMessageW(g_language,CB_SETCURSEL,0,0);
  g_iterationLabel=CreateWindowW(L"STATIC",L"Iterations:",WS_CHILD|WS_VISIBLE,440,56,70,22,hwnd,nullptr,nullptr,nullptr);
  g_iterations=CreateWindowW(L"EDIT",L"350",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_NUMBER,515,52,70,24,hwnd,(HMENU)ID_ITERATIONS,nullptr,nullptr);
  g_generateButton=CreateWindowW(L"BUTTON",L"Generate",WS_CHILD|WS_VISIBLE,600,50,110,28,hwnd,(HMENU)ID_GENERATE,nullptr,nullptr);
  g_resetButton=CreateWindowW(L"BUTTON",L"Reset zoom",WS_CHILD|WS_VISIBLE,720,50,110,28,hwnd,(HMENU)ID_RESET,nullptr,nullptr);
  g_status=CreateWindowW(L"STATIC",L"Ready",WS_CHILD|WS_VISIBLE,850,54,250,24,hwnd,nullptr,nullptr,nullptr);
  applyLanguage();
  HDC dc=GetDC(hwnd);g_memDC=CreateCompatibleDC(dc);ReleaseDC(hwnd,dc);render();
  for(HWND c=GetWindow(hwnd,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))SendMessageW(c,WM_SETFONT,(WPARAM)font,TRUE);
  return 0;}
 case WM_COMMAND:
  if(LOWORD(wp)==ID_GENERATE){generate();return 0;}
  if(LOWORD(wp)==ID_RESET){g_centerX=-0.5;g_centerY=0;g_scale=3.2;render();setStatus();InvalidateRect(hwnd,nullptr,FALSE);return 0;}
  if(LOWORD(wp)==ID_LANGUAGE&&HIWORD(wp)==CBN_SELCHANGE){g_russian=SendMessageW(g_language,CB_GETCURSEL,0,0)==0;applyLanguage();InvalidateRect(hwnd,nullptr,FALSE);}
  return 0;
 case WM_MOUSEWHEEL:{
  POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(hwnd,&p);
  if(p.y>90){g_scale*=GET_WHEEL_DELTA_WPARAM(wp)>0?0.78:1.28;render();setStatus();InvalidateRect(hwnd,nullptr,FALSE);}return 0;}
 case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(hwnd,&ps);if(g_memDC)BitBlt(dc,18,96,g_width,g_height,g_memDC,0,0,SRCCOPY);EndPaint(hwnd,&ps);return 0;}
 case WM_DESTROY:if(g_memDC)DeleteDC(g_memDC);PostQuitMessage(0);return 0;
 }return DefWindowProcW(hwnd,msg,wp,lp);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show){
 WNDCLASSW wc{};wc.lpfnWndProc=WndProc;wc.hInstance=instance;wc.lpszClassName=L"FractalGeneratorPlusWindow";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassW(&wc);
 HWND hwnd=CreateWindowW(wc.lpszClassName,L"Fractal Generator+",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,APP_W,APP_H,nullptr,nullptr,instance,nullptr);
 if(!hwnd)return 1;ShowWindow(hwnd,show);UpdateWindow(hwnd);MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return static_cast<int>(msg.wParam);
}