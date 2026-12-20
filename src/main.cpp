#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <string>
#include <vector>
#include <complex>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <thread>
#include <atomic>
#include <memory>
#include <cwctype>
#include <array>
#include <functional>
#include <fstream>
#include <filesystem>
#include <utility>
#include <commdlg.h>

namespace {
enum { ID_BACK=2001, ID_LANGUAGE=2002, ID_ITERATIONS=2003, ID_GENERATE=2004, ID_SEARCH=2005, ID_EXPORT=2006, ID_BACKGROUND=2007, ID_FERN_POINTS=2008, ID_FERN_TILT=2009, ID_ZOOM_TIMER=3001 };
constexpr UINT WM_RENDER_DONE=WM_APP+41;
HWND g_back{},g_language{},g_iterations{},g_iterationLabel{},g_generate{},g_status{},g_search{},g_export{},g_background{},g_backgroundLabel{},g_fernPoints{},g_fernPointsLabel{},g_fernTilt{},g_fernTiltLabel{};
bool g_russian=true,g_detail=false;
COLORREF g_backgroundColor=RGB(5,8,18);
int g_selected=0,g_scroll=0,g_maxIterations=350,g_fernPointCount=180000; double g_fernTiltAngle=0.0;
double g_cx=-0.5,g_cy=0,g_scale=3.2;
bool g_panActive=false;int g_panLastX=0,g_panLastY=0,g_panDx=0,g_panDy=0;
bool g_drag3D=false;double g_rotX=0.35,g_rotY=0.65,g_cameraDist=4.5;
std::vector<std::wstring> g_names;
std::vector<std::wstring> g_namesRu;
std::vector<int> g_visible;
std::vector<std::vector<DWORD>> g_thumbCache(101);
HDC g_fractalDC{}; HBITMAP g_fractalBitmap{}; int g_fw=620,g_fh=375;
std::vector<DWORD> g_pixels;
struct RenderResult { unsigned long long generation; std::vector<DWORD> pixels; };
std::shared_ptr<std::atomic<bool>> g_renderCancel;
std::atomic<unsigned long long> g_renderGeneration{0};
std::wstring tr(const wchar_t* en,const wchar_t* ru){return g_russian?ru:en;}
void makeFractal(HWND hwnd);
void recolorBackground(std::vector<DWORD>& pixels){
 const DWORD oldA=RGB(5,8,18),oldB=RGB(5,7,17),replacement=g_backgroundColor;
 for(auto& px:pixels)if(px==oldA||px==oldB)px=replacement;
}
void chooseBackground(HWND owner){
 static COLORREF custom[16]{};
 CHOOSECOLORW cc{};cc.lStructSize=sizeof(cc);cc.hwndOwner=owner;cc.lpCustColors=custom;cc.rgbResult=g_backgroundColor;cc.Flags=CC_FULLOPEN|CC_RGBINIT;
 if(ChooseColorW(&cc)){g_backgroundColor=cc.rgbResult;makeFractal(owner);InvalidateRect(owner,nullptr,FALSE);}
}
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
 const wchar_t* ru[]={L"Множество Мандельброта",L"Множество Жюлиа",L"Горящий корабль",L"Трикорн",L"Кельтский фрактал",L"Бизон",L"Перпендикулярный фрактал",L"Жюлиа горящего корабля",L"Нова",L"Феникс",L"Мультифрактал 3",L"Мультифрактал 4",L"Мультифрактал 5",L"Мультифрактал 6",L"Мультифрактал 7",L"Мультифрактал 8",L"Жюлиа 2",L"Жюлиа 3",L"Жюлиа 4",L"Жюлиа 5",L"Жюлиа 6",L"Жюлиа 7",L"Жюлиа 8",L"Жюлиа 9",L"Трикорн Жюлиа",L"Кельтский Жюлиа",L"Бизон Жюлиа",L"Перпендикулярный Жюлиа",L"Корабль 2",L"Корабль 3",L"Корабль 4",L"Корабль 5",L"Горящий корабль 6",L"Горящий корабль 7",L"Горящий корабль 8",L"Горящий корабль 9",L"Мультифрактал 9",L"Мультифрактал 10",L"Мультифрактал 11",L"Мультифрактал 12",L"Мультифрактал 13",L"Мультифрактал 14",L"Мультифрактал 15",L"Мультифрактал 16",L"Жюлиа 10",L"Жюлиа 11",L"Жюлиа 12",L"Жюлиа 13",L"Жюлиа 14",L"Жюлиа 15",L"Жюлиа 16",L"Жюлиа 17",L"Орбитальная ловушка",L"Паук",L"Человек войны",L"Сердце",L"Кролик Дуади",L"Диск Зигеля",L"Сан-Марко",L"Самолёт",L"Долина слонов",L"Тройная спираль",L"Окружность",L"Четыре угла",L"Звезда",L"Крест",L"Спираль",L"Дракон",L"Перо",L"Молния",L"Галактика",L"Коралл",L"Снежинка",L"Папоротник",L"Дерево",L"Треугольник Серпинского",L"Ковёр Серпинского",L"Губка Менгера",L"Кривая Коха",L"Снежинка Коха",L"Множество Кантора",L"Фрактал Виксека",L"Кривая Гильберта",L"Кривая Пеано",L"Кривая Леви",L"Кривая дракона",L"Т-квадрат",L"Круговая упаковка Аполлония",L"Папоротник Барнсли",L"Фрактальное пламя",L"Фрактал IFS",L"Случайное дерево",L"Кватернион Жюлиа",L"Луковица Мандельброта 3D",L"Коробка Мандельбокса 3D",L"Губка Менгера 3D",L"Треугольник Серпинского 3D",L"Упаковка Аполлония 3D",L"Кватернион Жюлиа 3D",L"Гибридный фрактал 3D",L"Сечение кватерниона 3D"};
 for(auto n:ru)g_namesRu.emplace_back(n);
}
DWORD palette(int i,int maxIterations){if(i>=maxIterations)return RGB(5,7,17);double t=(double)i/maxIterations;return RGB((int)(9*(1-t)*t*t*t*255),(int)(15*(1-t)*(1-t)*t*t*255),(int)(8.5*(1-t)*(1-t)*(1-t)*t*255));}
struct V3{double x,y,z;};
V3 operator+(V3 a,V3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
V3 operator-(V3 a,V3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
V3 operator*(V3 a,double k){return {a.x*k,a.y*k,a.z*k};}
double dot3(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
double len3(V3 a){return std::sqrt(dot3(a,a));}
V3 norm3(V3 a){double l=std::max(1e-12,len3(a));return a*(1.0/l);}
V3 abs3(V3 a){return {std::abs(a.x),std::abs(a.y),std::abs(a.z)};}
double boxSdf(V3 p,V3 b){V3 q=abs3(p)-b;return len3({std::max(q.x,0.0),std::max(q.y,0.0),std::max(q.z,0.0)})+std::min(std::max(q.x,std::max(q.y,q.z)),0.0);}
double fractalDistance(V3 p,int id){
 if(id==93){V3 z=p;double dr=1.0,r=0;for(int i=0;i<10;i++){r=len3(z);if(r>4)break;double theta=std::acos(std::clamp(z.z/std::max(r,1e-9),-1.0,1.0)),phi=std::atan2(z.y,z.x);dr=std::pow(r,7.0)*8.0*dr+1.0;double zr=std::pow(r,8.0);theta*=8.0;phi*=8.0;z={zr*std::sin(theta)*std::cos(phi),zr*std::sin(theta)*std::sin(phi),zr*std::cos(theta)};z=z+p;}r=len3(z);return 0.5*std::log(std::max(r,1e-9))*r/std::max(dr,1e-9);}
 if(id==94){V3 z=p;double dr=1.0;for(int i=0;i<12;i++){z={std::clamp(z.x,-1.0,1.0)*2-z.x,std::clamp(z.y,-1.0,1.0)*2-z.y,std::clamp(z.z,-1.0,1.0)*2-z.z};double r2=dot3(z,z);if(r2<0.25){z=z*4;dr*=4;}else if(r2<1.0){z=z*(1.0/r2);dr/=r2;}z=z*2+p;dr=dr*2;}return len3(z)/std::max(std::abs(dr),1e-8);}
 if(id==95){double d=boxSdf(p,{1,1,1});V3 q=p;double scale=1.0;for(int i=0;i<4;i++){q=abs3(q);if(q.x<q.y)std::swap(q.x,q.y);if(q.x<q.z)std::swap(q.x,q.z);if(q.y<q.z)std::swap(q.y,q.z);q=q*3.0-V3{2,2,2};scale*=3.0;double cut=boxSdf(q,{1.0,1.0,3.0})/scale;d=std::max(d,-cut);}return d;}
 if(id==96){V3 z=p;double scale=1.0;for(int i=0;i<9;i++){z=abs3(z);if(z.x<z.y)std::swap(z.x,z.y);if(z.x<z.z)std::swap(z.x,z.z);if(z.y<z.z)std::swap(z.y,z.z);z=z*2.0-V3{1,1,1};scale*=2.0;}return boxSdf(z,{0.8,0.8,0.8})/scale;}
 if(id==97){V3 z=p;double scale=1.0;for(int i=0;i<8;i++){double r2=dot3(z,z);if(r2<0.35){z=z*(1.0/std::max(r2,0.02));scale/=std::max(r2,0.02);}z=abs3(z);z=z*2.0-V3{1.0,1.0,1.0};scale*=2.0;}return (len3(z)-0.8)/std::max(scale,1e-8);}
 if(id==98||id==100){V3 z=p;double dr=1.0;for(int i=0;i<18;i++){double r=std::max(len3(z),1e-9);if(r>4)break;double theta=std::acos(std::clamp(z.z/r,-1.0,1.0)),phi=std::atan2(z.y,z.x);dr=2*r*dr+1;double zr=r*r;theta*=2;phi*=2;z={zr*std::sin(theta)*std::cos(phi),zr*std::sin(theta)*std::sin(phi),zr*std::cos(theta)};z=z+V3{-.2,.65,id==100?-.1:.2};}return 0.5*len3(z)*std::log(std::max(len3(z),1e-9))/std::max(dr,1e-9);}
 if(id==99){return std::min(fractalDistance(p,93),fractalDistance(p,94));}
 return boxSdf(p,{1,1,1});
}
DWORD shade3D(V3 p,V3 normal,int steps){V3 light=norm3({-0.55,0.8,-0.65});double diffuse=std::max(0.0,dot3(normal,light));double ao=1.0-std::min(0.35,steps*0.003);double spec=std::pow(std::max(0.0,dot3(norm3(light-normal*2.0),norm3(p*-1.0))),24.0)*0.25;int r=(int)std::clamp((28+65*diffuse+55*spec)*ao,0.0,255.0),g=(int)std::clamp((70+115*diffuse+65*spec)*ao,0.0,255.0),b=(int)std::clamp((130+120*diffuse+70*spec)*ao,0.0,255.0);return RGB(r,g,b);}
void render3D(std::vector<DWORD>& pixels,int w,int h,int id,double rotX,double rotY,double cameraDist,const std::atomic<bool>& cancel){
 const double aspect=(double)w/h,cs=std::cos(rotY),sn=std::sin(rotY),cp=std::cos(rotX),sp=std::sin(rotX);
 auto rotate=[&](V3 v){V3 a{v.x*cs-v.z*sn,v.y,v.x*sn+v.z*cs};return V3{a.x,a.y*cp-a.z*sp,a.y*sp+a.z*cp};};
 for(int y=0;y<h;y++){if(cancel.load(std::memory_order_relaxed))return;for(int x=0;x<w;x++){
  double sx=((x+0.5)/w*2-1)*aspect,sy=1-(y+0.5)/h*2;V3 ro=rotate({0,0,-cameraDist}),rd=norm3(rotate({sx*0.82,sy*0.82,1.0}));double t=0;bool hit=false;V3 p{};
  for(int step=0;step<90;step++){p=ro+rd*t;double d=fractalDistance(p,id);if(std::abs(d)<0.0015){hit=true;break;}t+=std::max(0.001,d*0.72);if(t>cameraDist+5)break;}
  DWORD color=RGB(5,8,18);if(hit){double e=0.002;V3 n=norm3({fractalDistance(p+V3{e,0,0},id)-fractalDistance(p-V3{e,0,0},id),fractalDistance(p+V3{0,e,0},id)-fractalDistance(p-V3{0,e,0},id),fractalDistance(p+V3{0,0,e},id)-fractalDistance(p-V3{0,0,e},id)});color=shade3D(p,n,0);double fog=std::clamp(t/14.0,0.0,0.55);BYTE rr=GetRValue(color),gg=GetGValue(color),bb=GetBValue(color);color=RGB((BYTE)(rr*(1-fog)+5*fog),(BYTE)(gg*(1-fog)+8*fog),(BYTE)(bb*(1-fog)+18*fog));}
  pixels[(size_t)y*w+x]=color;
 }}
}
int fractalIter(double x,double y,int selected,int maxIterations,const std::atomic<bool>& cancel){
 if(selected==92){double a=x,b=y,c=0,d=0;const double ca=-0.18,cb=0.62,cc=0.12,cd=-0.08;for(int i=0;i<maxIterations;i++){if((i&31)==0&&cancel.load(std::memory_order_relaxed))return maxIterations;double na=a*a-b*b-c*c-d*d+ca,nb=2*a*b+cb,nc=2*a*c+cc,nd=2*a*d+cd;a=na;b=nb;c=nc;d=nd;if(a*a+b*b+c*c+d*d>64)return i;}return maxIterations;}
 std::complex<double> c(x,y),z(0,0),previous(0,0);
 const bool julia=(selected>=16&&selected<=23)||(selected>=44&&selected<=51)||selected==1||selected==7||selected==24||selected==25||selected==26||selected==27;
 if(julia){z=c;int n=(selected>=44?selected-43:(selected>=16?selected-15:2));double a=0.285+0.035*(n%5),b=0.01+0.055*(n%4);c={-0.72+a*0.15,-0.18+b};}
 if(selected==1){z=c;c={-.745,.186};}
 if(selected==7){z=c;c={-.745,.186};}
 if(selected==8){z={x,y};}
 int power=2;
 if(selected>=10&&selected<=15)power=selected-7;
 if(selected>=36&&selected<=43)power=selected-27;
 if(selected>=16&&selected<=23)power=2+(selected-16)%5;
 if(selected>=44&&selected<=51)power=2+(selected-44)%6;
 if(selected>=28&&selected<=35)power=selected-26;
 for(int i=0;i<maxIterations;i++){
  if((i&31)==0&&cancel.load(std::memory_order_relaxed))return maxIterations;
  const std::complex<double> old=z;
  if(selected==8){
   if(std::abs(z)<1e-12)return i;
   z-= (z*z*z-std::complex<double>(1,0))/(3.0*z*z);
   if(std::abs(z*z*z-std::complex<double>(1,0))<1e-7)return i;
   continue;
  }
  if(selected==9){const std::complex<double> phoenixC(-.5,.0);z=z*z+c+phoenixC*previous;previous=old;
  }else if(selected==2||selected==7||(selected>=28&&selected<=35)){z={std::abs(z.real()),std::abs(z.imag())};z=std::pow(z,power)+c;
  }else if(selected==3||selected==24){z=std::conj(z);z=std::pow(z,power)+c;
  }else if(selected==4||selected==25){z=std::pow(z,power)+c;z={std::abs(z.real()),z.imag()};
  }else if(selected==5||selected==26){z=std::pow(z,power)+c;z={std::abs(z.real()),std::abs(z.imag())};
  }else if(selected==6||selected==27){z=std::pow(z,power)+c;z={z.real(),std::abs(z.imag())};
  }else if(selected==52){z=std::pow(z,power)+c;if(std::abs(z.real())<0.15||std::abs(z.imag())<0.15)return i;
  }else if(selected==53){c=(c+z)*0.5;z=z*z+c;
  }else if(selected==54){z=z*z+c+previous*std::complex<double>(0.25,0.1);previous=old;
  }else if(selected==55){z=z*z+c;z={z.real()*z.real()-z.imag()*z.imag(),2*std::abs(z.real()*z.imag())};
  }else if(selected==56){z=z*z+std::complex<double>(-0.123,0.745);
  }else if(selected==57){z=z*z+std::complex<double>(-0.39054,-0.58679);
  }else if(selected==58){z=std::pow(z,3)+c+std::complex<double>(0.15,0.05);
  }else if(selected==59){z=z*z+c;z={z.real()*z.real()-std::abs(z.imag()),2*z.real()*z.imag()};
  }else if(selected==60){z=std::pow(z,3)+c;z={std::abs(z.real()),z.imag()};
  }else if(selected==61){z=std::pow(z,3)+c;z={z.real(),std::abs(z.imag())};
  }else if(selected==62){z=z*z+c;z=std::complex<double>(std::abs(z.real())-0.3,std::abs(z.imag())-0.3);
  }else if(selected==63){z=std::pow(z,4)+c;z={std::abs(z.real()),std::abs(z.imag())};
  }else if(selected==64){z=std::pow(z,5)+c;
  }else if(selected==65){z=z*z+c;z=std::complex<double>(z.real()+0.2*z.imag(),z.imag()-0.2*z.real());
  }else if(selected==66){z=z*z+c;z=std::complex<double>(z.real()-0.35*z.imag(),z.imag()+0.35*z.real());
  }else if(selected==67){z=std::pow(z,3)+c+std::complex<double>(0.1,0.1);
  }else if(selected==68){z=std::pow(z,2)+c;z={std::abs(z.real()),z.imag()};
  }else if(selected==69){z=std::pow(z,3)+c;z={z.real(),std::abs(z.imag())};
  }else if(selected==70){z=std::pow(z,4)+c;
  }else if(selected==71){z=std::pow(z,5)+c;
  }else if(selected==72){z=std::pow(z,6)+c;
  }else{z=std::pow(z,power)+c;}
  if(std::norm(z)>256.0)return i;
 }
 return maxIterations;
}

bool renderSpecial2D(std::vector<DWORD>& pixels,int w,int h,int id,double cx,double cy,double scale,int iterations,int fernPoints,double fernTilt,const std::atomic<bool>& cancel){
 if(!(id==73||id==74||(id>=77&&id<=91)))return false;
 std::fill(pixels.begin(),pixels.end(),RGB(5,8,18));
 const double aspect=(double)w/h;
 auto screen=[&](double x,double y){return std::pair<int,int>{(int)std::lround(((x-cx)/(scale*aspect)+0.5)*(w-1)),(int)std::lround(((y-cy)/scale+0.5)*(h-1))};};
 auto dot=[&](double x,double y,DWORD color=RGB(90,205,150)){auto q=screen(x,y);if(q.first>=0&&q.first<w&&q.second>=0&&q.second<h)pixels[(size_t)q.second*w+q.first]=color;};
 auto line=[&](double x1,double y1,double x2,double y2,DWORD color=RGB(90,205,150)){auto a=screen(x1,y1),b=screen(x2,y2);int dx=std::abs(b.first-a.first),sx=a.first<b.first?1:-1,dy=-std::abs(b.second-a.second),sy=a.second<b.second?1:-1,err=dx+dy;for(;;){if(a.first>=0&&a.first<w&&a.second>=0&&a.second<h)pixels[(size_t)a.second*w+a.first]=color;if(a.first==b.first&&a.second==b.second)break;int e=2*err;if(e>=dy){err+=dy;a.first+=sx;}if(e<=dx){err+=dx;a.second+=sy;}}};
 if(id==73||id==88||id==90){
  double x=0,y=0;unsigned int seed=1234567;const double tilt=fernTilt*3.14159265358979323846/180.0,ct=std::cos(tilt),st=std::sin(tilt);for(int i=0;i<fernPoints;i++){if((i&4095)==0&&cancel.load())return true;seed=1664525u*seed+1013904223u;double r=(seed>>8)*(1.0/16777216.0);double nx,ny;if(r<0.01){nx=0;ny=0.16*y;}else if(r<0.86){nx=0.85*x+0.04*y;ny=-0.04*x+0.85*y+1.6;}else if(r<0.93){nx=0.2*x-0.26*y;ny=0.23*x+0.22*y+1.6;}else{nx=-0.15*x+0.28*y;ny=0.26*x+0.24*y+0.44;}x=nx;y=ny;double fx=x/2.8-0.05,fy=(y-5.0)/5.5;dot(fx*ct-fy*st,fx*st+fy*ct,RGB(85,205,135));}return true;
 }
 if(id==74||id==91){
  struct Branch{double x,y,angle,len;int depth;};std::vector<Branch> stack{{0,-0.85,1.57079632679,0.72,0}};
  while(!stack.empty()){if(cancel.load())return true;auto b=stack.back();stack.pop_back();if(b.depth>=iterations||b.len<0.006)continue;double ex=b.x+std::cos(b.angle)*b.len,ey=b.y+std::sin(b.angle)*b.len;line(b.x,b.y,ex,ey,RGB((BYTE)(60+b.depth*12),(BYTE)(175+b.depth*6),90));stack.push_back({ex,ey,b.angle-0.55,b.len*0.5,b.depth+1});stack.push_back({ex,ey,b.angle+0.55,b.len*0.5,b.depth+1});}return true;
 }
 if(id==77||id==81||id==86){
  std::function<void(double,double,double,int)> square=[&](double x,double y,double size,int depth){if(cancel.load()||depth>iterations)return;double half=size/2;if(id==86){line(x-half,y-half,x+half,y-half);line(x+half,y-half,x+half,y+half);line(x+half,y+half,x-half,y+half);line(x-half,y+half,x-half,y-half);}else if(depth==0||id==77){line(x-half,y-half,x+half,y-half);line(x+half,y-half,x+half,y+half);line(x+half,y+half,x-half,y+half);line(x-half,y+half,x-half,y-half);}if(depth==0)return;for(int yy=-1;yy<=1;yy++)for(int xx=-1;xx<=1;xx++){if(id==77&&xx==0&&yy==0)continue;if(id==81&&std::abs(xx)+std::abs(yy)>1)continue;if(id==86&&xx==0&&yy==0)continue;square(x+xx*size/3,y+yy*size/3,size/3,depth-1);}};
  square(0,0,1.7,iterations);return true;
 }
 if(id==80){
  for(int level=0;level<7;level++){int count=1<<level;double y=0.72-level*0.21,seg=1.5/count;for(int i=0;i<count;i++)if((i%3)==0||level==0)line(-0.75+i*seg,y,-0.75+(i+1)*seg,y,RGB(100,190,240));}return true;
 }
 if(id==78||id==79||id==84){
  std::vector<std::pair<double,double>> pts{{-0.75,-0.25},{0.75,-0.25}};
  int depth=id==84?12:5;
  for(int k=0;k<depth;k++){std::vector<std::pair<double,double>> next;next.reserve(pts.size()*4);for(size_t i=0;i+1<pts.size();i++){auto a=pts[i],b=pts[i+1];double dx=(b.first-a.first)/3,dy=(b.second-a.second)/3;next.push_back(a);double sign=(id==84?1.0:-1.0);double px=a.first+dx,py=a.second+dy;double qx=a.first+2*dx,qy=a.second+2*dy;double mx=(px+qx)/2-sign*(qy-py)*0.8660254,my=(py+qy)/2+sign*(qx-px)*0.8660254;next.push_back({px,py});next.push_back({mx,my});next.push_back({qx,qy});}next.push_back(pts.back());pts.swap(next);}
  if(id==79){auto base=pts;for(int side=0;side<3;side++){double ang=side*2.09439510239;for(size_t i=0;i+1<base.size();i++){auto rot=[&](auto p){return std::pair<double,double>{p.first*std::cos(ang)-p.second*std::sin(ang),p.first*std::sin(ang)+p.second*std::cos(ang)};};auto a=rot(base[i]),b=rot(base[i+1]);line(a.first,a.second,b.first,b.second,RGB(100,190,245));}}}else for(size_t i=0;i+1<pts.size();i++)line(pts[i].first,pts[i].second,pts[i+1].first,pts[i+1].second);return true;
 }
 if(id==82){
  std::vector<std::pair<double,double>> pts;
  std::function<void(int,double,double,double,double,double,double)> hilbert=[&](int level,double x,double y,double xi,double xj,double yi,double yj){if(level<=0){pts.push_back({x+(xi+yi)/2.0,y+(xj+yj)/2.0});return;}hilbert(level-1,x,y,yi/2,yj/2,xi/2,xj/2);hilbert(level-1,x+xi/2,y+xj/2,xi/2,xj/2,yi/2,yj/2);hilbert(level-1,x+xi/2+yi/2,y+xj/2+yj/2,xi/2,xj/2,yi/2,yj/2);hilbert(level-1,x+xi/2+yi,y+xj/2+yj, -yi/2,-yj/2,-xi/2,-xj/2);};
  hilbert(5,-0.75,-0.75,1.5,0,0,1.5);for(size_t i=0;i+1<pts.size();i++)line(pts[i].first,pts[i].second,pts[i+1].first,pts[i+1].second,RGB(120,185,255));return true;
 }
 if(id==83){
  std::function<void(int,double,double,double)> peano=[&](int depth,double x,double y,double size){if(cancel.load()||depth==0){dot(x,y,RGB(110,200,245));return;}double step=size/3;for(int row=0;row<3;row++){for(int col=0;col<3;col++){int actual=(row%2==0)?col:2-col;peano(depth-1,x+(actual-1)*step,y+(1-row)*step,step);}}};
  peano(4,0,0,0.72);return true;
 }
 if(id==85){
  std::vector<std::pair<double,double>> pts{{0,0},{1,0}};
  for(int k=0;k<13;k++){auto old=pts;auto pivot=old.back();for(int j=(int)old.size()-2;j>=0;j--){double dx=old[j].first-pivot.first,dy=old[j].second-pivot.second;pts.push_back({pivot.first-dy,pivot.second+dx});}}
  double minx=1e9,maxx=-1e9,miny=1e9,maxy=-1e9;for(auto p:pts){minx=std::min(minx,p.first);maxx=std::max(maxx,p.first);miny=std::min(miny,p.second);maxy=std::max(maxy,p.second);}double sc=1.35/std::max(maxx-minx,maxy-miny);
  for(size_t i=0;i+1<pts.size();i++)line((pts[i].first-(minx+maxx)/2)*sc,(pts[i].second-(miny+maxy)/2)*sc,(pts[i+1].first-(minx+maxx)/2)*sc,(pts[i+1].second-(miny+maxy)/2)*sc,RGB(120,185,255));return true;
 }
 if(id==87||id==89){
  unsigned int seed=987654321;for(int i=0;i<110000;i++){if((i&2047)==0&&cancel.load())return true;seed=1103515245u*seed+12345u;double a=((seed>>8)&65535)/65535.0;seed=1103515245u*seed+12345u;double b=((seed>>8)&65535)/65535.0;double x=2*a-1,y=2*b-1;if(id==87){double r=std::sqrt(x*x+y*y);if(r<0.95&&r>0.04&&std::abs(std::sin(13*std::atan2(y,x)))<0.85)dot(x,y,RGB(210,165,100));}else{double nx=std::sin(3*y)+0.45*x,ny=std::sin(3*x)-0.35*y;dot(nx*0.35,ny*0.35,RGB(230,110,180));}}return true;
 }
 return false;
}


bool export3DModel(HWND owner,int id){
 wchar_t path[MAX_PATH]=L"Fractal Model.obj";OPENFILENAMEW ofn{};ofn.lStructSize=sizeof(ofn);ofn.hwndOwner=owner;ofn.lpstrFilter=L"Wavefront OBJ (*.obj)\0*.obj\0All files (*.*)\0*.*\0";ofn.lpstrFile=path;ofn.nMaxFile=MAX_PATH;ofn.lpstrDefExt=L"obj";ofn.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;
 if(!GetSaveFileNameW(&ofn))return false;
 const int n=56;const double bound=1.6,step=(2.0*bound)/n,threshold=step*0.48;std::vector<unsigned char> inside((size_t)n*n*n);
 auto at=[&](int x,int y,int z)->size_t{return ((size_t)z*n+y)*n+x;};
 for(int z=0;z<n;z++)for(int y=0;y<n;y++)for(int x=0;x<n;x++){V3 p{-bound+(x+0.5)*step,-bound+(y+0.5)*step,-bound+(z+0.5)*step};inside[at(x,y,z)]=fractalDistance(p,id)<threshold?1:0;}
 std::ofstream out{std::filesystem::path(path)};if(!out)return false;out<<"# Fractal Generator+ 0.2.5 generated mesh\n";
 unsigned long long vertex=1;
 auto face=[&](std::array<V3,4> q){for(auto p:q)out<<"v "<<p.x<<" "<<p.y<<" "<<p.z<<"\n";out<<"f "<<vertex<<" "<<vertex+1<<" "<<vertex+2<<" "<<vertex+3<<"\n";vertex+=4;};
 for(int z=0;z<n;z++)for(int y=0;y<n;y++)for(int x=0;x<n;x++){if(!inside[at(x,y,z)])continue;double x0=-bound+x*step,x1=x0+step,y0=-bound+y*step,y1=y0+step,z0=-bound+z*step,z1=z0+step;
  auto empty=[&](int a,int b,int c){return a<0||b<0||c<0||a>=n||b>=n||c>=n||!inside[at(a,b,c)];};
  if(empty(x-1,y,z))face({V3{x0,y0,z0},V3{x0,y0,z1},V3{x0,y1,z1},V3{x0,y1,z0}});
  if(empty(x+1,y,z))face({V3{x1,y0,z0},V3{x1,y1,z0},V3{x1,y1,z1},V3{x1,y0,z1}});
  if(empty(x,y-1,z))face({V3{x0,y0,z0},V3{x1,y0,z0},V3{x1,y0,z1},V3{x0,y0,z1}});
  if(empty(x,y+1,z))face({V3{x0,y1,z0},V3{x0,y1,z1},V3{x1,y1,z1},V3{x1,y1,z0}});
  if(empty(x,y,z-1))face({V3{x0,y0,z0},V3{x0,y1,z0},V3{x1,y1,z0},V3{x1,y0,z0}});
  if(empty(x,y,z+1))face({V3{x0,y0,z1},V3{x1,y0,z1},V3{x1,y1,z1},V3{x0,y1,z1}});
 }
 return out.good();
}

void makeFractal(HWND hwnd){
 if(g_renderCancel)g_renderCancel->store(true,std::memory_order_relaxed);
 auto cancel=std::make_shared<std::atomic<bool>>(false);g_renderCancel=cancel;
 const auto generation=++g_renderGeneration;
 const int width=g_fw,height=g_fh,selected=g_selected,maxIterations=g_maxIterations,fernPoints=g_fernPointCount; const double fernTilt=g_fernTiltAngle;
 const double cx=g_cx,cy=g_cy,scale=g_scale,rotX=g_rotX,rotY=g_rotY,cameraDist=g_cameraDist;
 std::thread([hwnd,cancel,generation,width,height,selected,maxIterations,fernPoints,fernTilt,cx,cy,scale,rotX,rotY,cameraDist](){
  auto result=new RenderResult();result->generation=generation;result->pixels.resize((size_t)width*height);
  if(selected>=93&&selected<=100){render3D(result->pixels,width,height,selected,rotX,rotY,cameraDist,*cancel);recolorBackground(result->pixels);if(cancel->load(std::memory_order_relaxed)||generation!=g_renderGeneration.load()){delete result;return;}if(!PostMessageW(hwnd,WM_RENDER_DONE,0,(LPARAM)result))delete result;return;}
  if(renderSpecial2D(result->pixels,width,height,selected,cx,cy,scale,maxIterations,fernPoints,fernTilt,*cancel)){recolorBackground(result->pixels);if(cancel->load(std::memory_order_relaxed)||generation!=g_renderGeneration.load()){delete result;return;}if(!PostMessageW(hwnd,WM_RENDER_DONE,0,(LPARAM)result))delete result;return;}
  const double aspect=(double)width/height;
  for(int y=0;y<height;y++){if(cancel->load(std::memory_order_relaxed)){delete result;return;}
   for(int x=0;x<width;x++){
    int it=maxIterations;
    double re=cx+((double)x/width-.5)*scale*aspect,im=cy+((double)y/height-.5)*scale;
    if(selected==75){double u=(re+1.0)*0.5,v=(im+1.0)*0.5;bool inside=false;if(v>=0&&v<=1&&u>=0&&u<=1){int row=std::clamp((int)(v*1024),0,1023);if(row==0)inside=std::abs(u-0.5)<0.002;else{double half=0.5*v,left=0.5-half;if(u>=left&&u<=0.5+half){int col=std::clamp((int)std::lround((u-left)/(2*half)*row),0,row);inside=((col&(row-col))==0);}}}it=inside?0:maxIterations;
    }else if(selected==76){double u=(re+1.0)*0.5,v=(im+1.0)*0.5;bool inside=(u>=0&&u<=1&&v>=0&&v<=1);int ax=(int)(std::clamp(u,0.0,0.999999)*729),ay=(int)(std::clamp(v,0.0,0.999999)*729);while(inside&&(ax||ay)){if(ax%3==1&&ay%3==1)inside=false;ax/=3;ay/=3;}it=inside?maxIterations:0;
    }else{it=fractalIter(re,im,selected,maxIterations,*cancel);}
    result->pixels[(size_t)y*width+x]=palette(it,maxIterations);
   }
  }
  if(cancel->load(std::memory_order_relaxed)||generation!=g_renderGeneration.load()){delete result;return;}
  recolorBackground(result->pixels);if(!PostMessageW(hwnd,WM_RENDER_DONE,0,(LPARAM)result))delete result;
 }).detach();
}
void presentFractal(const RenderResult* result){
 if(!result||!g_fractalDC)return;g_pixels=result->pixels;
 BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=g_fw;bi.bmiHeader.biHeight=-g_fh;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 StretchDIBits(g_fractalDC,0,0,g_fw,g_fh,0,0,g_fw,g_fh,g_pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
}
void zoomAt(HWND w,double factor,int mouseX,int mouseY){
 const double oldScale=g_scale,newScale=std::clamp(oldScale*factor,1e-12,1e12);
 const double aspect=(double)g_fw/g_fh;
 const double px=std::clamp((double)(mouseX-24)/g_fw,0.0,1.0),py=std::clamp((double)(mouseY-90)/g_fh,0.0,1.0);
 const double anchorX=g_cx+(px-.5)*oldScale*aspect,anchorY=g_cy+(py-.5)*oldScale;
 g_scale=newScale;g_cx=anchorX-(px-.5)*newScale*aspect;g_cy=anchorY-(py-.5)*newScale;
 makeFractal(w);InvalidateRect(w,nullptr,FALSE);
}
void showDetail(HWND w,bool detail){
 g_detail=detail;ShowWindow(g_back,detail?SW_SHOW:SW_HIDE);ShowWindow(g_search,detail?SW_HIDE:SW_SHOW);ShowWindow(g_iterations,detail?SW_SHOW:SW_HIDE);ShowWindow(g_iterationLabel,detail?SW_SHOW:SW_HIDE);ShowWindow(g_generate,detail?SW_SHOW:SW_HIDE);ShowWindow(g_status,detail?SW_SHOW:SW_HIDE);ShowWindow(g_export,detail&&g_selected>=93&&g_selected<=100?SW_SHOW:SW_HIDE);ShowWindow(g_background,detail?SW_SHOW:SW_HIDE);bool fern=detail&&(g_selected==73||g_selected==88);ShowWindow(g_fernPoints,fern?SW_SHOW:SW_HIDE);ShowWindow(g_fernPointsLabel,fern?SW_SHOW:SW_HIDE);ShowWindow(g_fernTilt,fern?SW_SHOW:SW_HIDE);ShowWindow(g_fernTiltLabel,fern?SW_SHOW:SW_HIDE);
 InvalidateRect(w,nullptr,TRUE);
}
std::wstring shownName(int i){return g_russian&&i>=0&&i<(int)g_namesRu.size()?g_namesRu[i]:g_names[i];}
void rebuildVisible(){
 wchar_t query[256]{};if(g_search)GetWindowTextW(g_search,query,256);
 std::wstring q=query;std::transform(q.begin(),q.end(),q.begin(),[](wchar_t c){return (wchar_t)towlower(c);});
 g_visible.clear();
 for(int i=0;i<(int)g_names.size();++i){
  std::wstring n=shownName(i);std::transform(n.begin(),n.end(),n.begin(),[](wchar_t c){return (wchar_t)towlower(c);});
  if(q.empty()||n.find(q)!=std::wstring::npos)g_visible.push_back(i);
 }
 g_scroll=0;
}
void applyLanguage(){
 SetWindowTextW(g_back,tr(L"Back to gallery",L"Назад в галерею").c_str());
 SetWindowTextW(g_iterationLabel,tr(L"Iterations",L"Количество итераций").c_str());
 SetWindowTextW(g_generate,tr(L"Generate",L"Сгенерировать").c_str());
 SetWindowTextW(g_status,tr(L"Ready",L"Готово").c_str());
 SetWindowTextW(g_export,tr(L"Export 3D model (OBJ)",L"Экспорт 3D-модели (OBJ)").c_str());
 SetWindowTextW(g_backgroundLabel,tr(L"Background",L"Фон").c_str());SetWindowTextW(g_fernPointsLabel,tr(L"Number of points",L"Количество точек").c_str());SetWindowTextW(g_fernTiltLabel,tr(L"Tilt angle",L"Угол наклона").c_str());
 if(g_background){int old=(int)SendMessageW(g_background,CB_GETCURSEL,0,0);SendMessageW(g_background,CB_RESETCONTENT,0,0);const wchar_t* en[]={L"Dark navy",L"Black",L"White",L"Gray",L"Purple",L"Custom color..."};const wchar_t* ru[]={L"Тёмно-синий",L"Чёрный",L"Белый",L"Серый",L"Фиолетовый",L"Свой цвет..."};for(int i=0;i<6;i++)SendMessageW(g_background,CB_ADDSTRING,0,(LPARAM)(g_russian?ru[i]:en[i]));SendMessageW(g_background,CB_SETCURSEL,old>=0?old:0,0);}
 if(g_search)SendMessageW(g_search,EM_SETCUEBANNER,TRUE,(LPARAM)tr(L"Search fractals...",L"Поиск фрактала...").c_str());
}
void drawThumb(HDC dc,int x,int y,int w,int h,int idx){
 const int tw=80,th=50;auto& pix=g_thumbCache[idx];
 if(pix.empty()){
  pix.resize((size_t)tw*th);std::atomic<bool> neverCancel{false};
  if(idx>=93&&idx<=100){render3D(pix,tw,th,idx,0.35,0.65,4.5,neverCancel);}else if(!renderSpecial2D(pix,tw,th,idx,-0.5,0,3.2,5,180000,0.0,neverCancel)){
  for(int py=0;py<th;py++)for(int px=0;px<tw;px++){
   double re=(px/(double)(tw-1)-.5)*3.2,im=(py/(double)(th-1)-.5)*2.0;
   int it=48;
   if(idx==75){
    const int row=std::min(127,(int)((double)py/th*127));const double nx=(double)px/(tw-1);
    const double hw=.5*(double)row/127.0,left=.5-hw;bool inside=false;
    if(row==0)inside=std::abs(nx-.5)<.02;
    else if(nx>=left&&nx<=.5+hw){int col=std::clamp((int)std::lround((nx-left)/(2*hw)*row),0,row);inside=((col&(row-col))==0);}
    it=inside?48:0;
   }else if(idx==76){
    int ax=(int)((double)px/tw*81),ay=(int)((double)py/th*81);bool inside=true;
    while(ax||ay){if(ax%3==1&&ay%3==1){inside=false;break;}ax/=3;ay/=3;}it=inside?48:0;
   }else it=fractalIter(re,im,idx,48,neverCancel);
   double t=it/48.0;pix[(size_t)py*tw+px]=RGB((BYTE)(8+235*t),(BYTE)(18+160*(1-t)),(BYTE)(55+195*(1-t)));
  }
  }
 }
 BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=tw;bi.bmiHeader.biHeight=-th;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
 RECT r{x,y,x+w,y+h};HBRUSH bg=CreateSolidBrush(RGB(7,9,18));FillRect(dc,&r,bg);DeleteObject(bg);
 SetStretchBltMode(dc,HALFTONE);StretchDIBits(dc,x,y,w,h,0,0,tw,th,pix.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
 HBRUSH frame=CreateSolidBrush(RGB(20,30,48));FrameRect(dc,&r,frame);DeleteObject(frame);
}
LRESULT CALLBACK WndProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
 switch(m){
 case WM_CREATE:{
  initNames();HFONT f=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
  g_search=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,200,24,360,34,w,(HMENU)ID_SEARCH,nullptr,nullptr);rebuildVisible();
  g_back=CreateWindowW(L"BUTTON",L"Back to gallery",WS_CHILD|WS_VISIBLE,24,24,150,34,w,(HMENU)ID_BACK,nullptr,nullptr);
  g_language=CreateWindowW(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_CHILD|WS_VISIBLE,1040,24,150,100,w,(HMENU)ID_LANGUAGE,nullptr,nullptr);
  SendMessageW(g_language,CB_ADDSTRING,0,(LPARAM)L"Русский");SendMessageW(g_language,CB_ADDSTRING,0,(LPARAM)L"English");SendMessageW(g_language,CB_SETCURSEL,0,0);
  g_iterationLabel=CreateWindowW(L"STATIC",L"Количество итераций",WS_CHILD,720,110,250,28,w,nullptr,nullptr,nullptr);
  g_iterations=CreateWindowW(L"EDIT",L"350",WS_CHILD|WS_BORDER|ES_NUMBER,720,145,220,36,w,(HMENU)ID_ITERATIONS,nullptr,nullptr);
  g_generate=CreateWindowW(L"BUTTON",L"Сгенерировать",WS_CHILD,900,440,260,60,w,(HMENU)ID_GENERATE,nullptr,nullptr);
  g_status=CreateWindowW(L"STATIC",L"Готово",WS_CHILD,720,510,400,30,w,nullptr,nullptr,nullptr);
  g_export=CreateWindowW(L"BUTTON",L"Export 3D model (OBJ)",WS_CHILD|BS_PUSHBUTTON,720,210,260,42,w,(HMENU)ID_EXPORT,nullptr,nullptr);
  g_backgroundLabel=CreateWindowW(L"STATIC",L"Фон",WS_CHILD,720,275,180,24,w,nullptr,nullptr,nullptr);
  g_background=CreateWindowW(L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_CHILD,720,300,240,150,w,(HMENU)ID_BACKGROUND,nullptr,nullptr);
  g_fernPointsLabel=CreateWindowW(L"STATIC",L"Количество точек",WS_CHILD,720,350,200,24,w,nullptr,nullptr,nullptr);g_fernPoints=CreateWindowW(L"EDIT",L"180000",WS_CHILD|WS_BORDER|ES_NUMBER,720,375,220,30,w,(HMENU)ID_FERN_POINTS,nullptr,nullptr);
  g_fernTiltLabel=CreateWindowW(L"STATIC",L"Угол наклона",WS_CHILD,720,410,200,24,w,nullptr,nullptr,nullptr);g_fernTilt=CreateWindowW(L"EDIT",L"0",WS_CHILD|WS_BORDER|ES_AUTOHSCROLL,720,435,220,30,w,(HMENU)ID_FERN_TILT,nullptr,nullptr);
  HDC dc=GetDC(w);g_fractalDC=CreateCompatibleDC(dc);g_fractalBitmap=CreateCompatibleBitmap(dc,g_fw,g_fh);SelectObject(g_fractalDC,g_fractalBitmap);ReleaseDC(w,dc);
  for(HWND c=GetWindow(w,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))SendMessageW(c,WM_SETFONT,(WPARAM)f,TRUE);
  makeFractal(w);applyLanguage();showDetail(w,false);return 0;}
 case WM_COMMAND:
  if(LOWORD(wp)==ID_BACK){showDetail(w,false);return 0;}
  if(LOWORD(wp)==ID_BACKGROUND&&HIWORD(wp)==CBN_SELCHANGE){int choice=(int)SendMessageW(g_background,CB_GETCURSEL,0,0);const COLORREF colors[]={RGB(5,8,18),RGB(0,0,0),RGB(245,245,245),RGB(128,128,128),RGB(42,18,65)};if(choice>=0&&choice<5){g_backgroundColor=colors[choice];makeFractal(w);InvalidateRect(w,nullptr,FALSE);}else if(choice==5)chooseBackground(w);return 0;}
  if(LOWORD(wp)==ID_EXPORT){if(g_selected>=93&&g_selected<=100){bool ok=export3DModel(w,g_selected);SetWindowTextW(g_status,ok?tr(L"OBJ model exported.",L"3D-модель OBJ сохранена.").c_str():tr(L"Export cancelled or failed.",L"Экспорт отменён или не удался.").c_str());}return 0;}
  if(LOWORD(wp)==ID_SEARCH&&HIWORD(wp)==EN_CHANGE){rebuildVisible();InvalidateRect(w,nullptr,TRUE);return 0;}
  if(LOWORD(wp)==ID_LANGUAGE&&HIWORD(wp)==CBN_SELCHANGE){g_russian=SendMessageW(g_language,CB_GETCURSEL,0,0)==0;applyLanguage();InvalidateRect(w,nullptr,TRUE);return 0;}
  if(LOWORD(wp)==ID_GENERATE){wchar_t b[32]{};GetWindowTextW(g_iterations,b,32);bool stepFractal=(g_selected==74||g_selected==77||g_selected==91);g_maxIterations=std::clamp(_wtoi(b),stepFractal?1:50,stepFractal?8:5000);if(g_selected==73||g_selected==88){wchar_t p[32]{},t[32]{};GetWindowTextW(g_fernPoints,p,32);GetWindowTextW(g_fernTilt,t,32);g_fernPointCount=std::clamp(_wtoi(p),1000,1000000);g_fernTiltAngle=std::clamp(_wtof(t),-90.0,90.0);}makeFractal(w);InvalidateRect(w,nullptr,FALSE);return 0;}
  return 0;
 case WM_LBUTTONDOWN:
  if(g_detail){
   int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);
   if(x>=24&&x<24+g_fw&&y>=90&&y<90+g_fh){g_panActive=true;g_drag3D=(g_selected>=93&&g_selected<=100);g_panLastX=x;g_panLastY=y;g_panDx=g_panDy=0;SetCapture(w);}
  }else{
   int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp)+g_scroll;int col=(x-24)/270,row=(y-80)/220;
   if(x>=24&&col>=0&&col<4&&row>=0){int pos=row*4+col;if(pos<(int)g_visible.size()){
    g_selected=g_visible[pos];g_cx=-.5;g_cy=0;g_scale=3.2;g_rotX=0.35;g_rotY=0.65;g_cameraDist=4.5;g_panActive=false;g_panDx=g_panDy=0;if(g_selected==74||g_selected==77||g_selected==91){g_maxIterations=4;SetWindowTextW(g_iterations,L"4");}else{g_maxIterations=350;SetWindowTextW(g_iterations,L"350");}makeFractal(w);showDetail(w,true);
   }}
  }return 0;
 case WM_MOUSEMOVE:
  if(g_detail&&g_panActive){int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp),dx=x-g_panLastX,dy=y-g_panLastY;g_panLastX=x;g_panLastY=y;if(std::abs(dx)+std::abs(dy)>=1){g_panDx+=dx;g_panDy+=dy;if(g_drag3D){g_rotY+=(double)dx*0.008;g_rotX=std::clamp(g_rotX+(double)dy*0.008,-1.45,1.45);}else{g_cx-=(double)dx/g_fw*g_scale*((double)g_fw/g_fh);g_cy-=(double)dy/g_fh*g_scale;}InvalidateRect(w,nullptr,FALSE);}}return 0;
 case WM_LBUTTONUP:
  if(g_detail&&g_panActive){ReleaseCapture();g_panActive=false;g_drag3D=false;g_panDx=g_panDy=0;makeFractal(w);InvalidateRect(w,nullptr,FALSE);}return 0;
 case WM_MOUSEWHEEL:
  if(!g_detail){g_scroll-=GET_WHEEL_DELTA_WPARAM(wp)/120*70;g_scroll=std::clamp(g_scroll,0,std::max(0,((int)g_visible.size()+3)/4*220-500));InvalidateRect(w,nullptr,TRUE);}
  else if(!g_panActive){if(g_selected>=93&&g_selected<=100){g_cameraDist=std::clamp(g_cameraDist*(GET_WHEEL_DELTA_WPARAM(wp)>0?0.85:1.18),2.0,12.0);makeFractal(w);InvalidateRect(w,nullptr,FALSE);}else{POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};ScreenToClient(w,&p);zoomAt(w,GET_WHEEL_DELTA_WPARAM(wp)>0?.8:1.25,p.x,p.y);}}return 0;
 case WM_RENDER_DONE:{auto result=(RenderResult*)lp;if(result){if(result->generation==g_renderGeneration.load()){presentFractal(result);InvalidateRect(w,nullptr,FALSE);}delete result;}return 0;}
 case WM_TIMER:return 0;
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT rc;GetClientRect(w,&rc);
  if(!g_detail){
   SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(20,20,20));
   for(int pos=0;pos<(int)g_visible.size();pos++){int i=g_visible[pos];int col=pos%4,row=pos/4;int x=24+col*270,y=80+row*220-g_scroll;if(y<-190||y>rc.bottom)continue;
    drawThumb(dc,x,y,240,150,i);RECT t{x,y+158,x+245,y+184};DrawTextW(dc,shownName(i).c_str(),-1,&t,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);
    std::wstring sub=(i==0?tr(L"An infinite set with a complex boundary",L"Бесконечное множество со сложной границей"):i==77?tr(L"A 3D fractal made from repeating cubes",L"3D-фрактал из повторяющихся кубов"):tr(L"Explore this fractal",L"Открыть этот фрактал"));
    RECT s{x,y+184,x+245,y+204};SetTextColor(dc,RGB(95,95,95));DrawTextW(dc,sub.c_str(),-1,&s,DT_LEFT|DT_SINGLELINE|DT_END_ELLIPSIS);SetTextColor(dc,RGB(20,20,20));
   }
  }else{
   HBRUSH bg=CreateSolidBrush(g_backgroundColor);RECT imageRect{24,90,24+g_fw,90+g_fh};FillRect(dc,&imageRect,bg);DeleteObject(bg);
   if(g_fractalDC){int saved=SaveDC(dc);IntersectClipRect(dc,imageRect.left,imageRect.top,imageRect.right,imageRect.bottom);BitBlt(dc,24+(!g_drag3D&&g_panActive?g_panDx:0),90+(!g_drag3D&&g_panActive?g_panDy:0),g_fw,g_fh,g_fractalDC,0,0,SRCCOPY);RestoreDC(dc,saved);}
   SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(15,15,15));HFONT big=CreateFontW(28,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");HGDIOBJ old=SelectObject(dc,big);
   RECT title{24,480,650,530};DrawTextW(dc,shownName(g_selected).c_str(),-1,&title,DT_LEFT|DT_SINGLELINE);SelectObject(dc,old);DeleteObject(big);
   std::wstring note=(g_selected>=93&&g_selected<=100?tr(L"3D model: drag to rotate, mouse wheel to zoom.",L"3D-модель: перетаскивай мышью для вращения, колесо — масштаб."):tr(L"Drag to move the fractal view; use the mouse wheel to zoom.",L"Перетаскивай, чтобы перемещать обзор фрактала; колесо — масштаб."));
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
 HWND w=CreateWindowW(wc.lpszClassName,L"Fractal Generator+ 0.2.7",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,1240,720,nullptr,nullptr,h,nullptr);if(!w)return 1;
 ShowWindow(w,show);UpdateWindow(w);MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return (int)msg.wParam;
}