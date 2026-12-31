#include "../Source/FxWindowGuard.h"
#include <cassert>
int main() {
 using G=GranularLab::FxWindowGuard;
 using A=G::Action;
 G g;
 for(int i=0;i<120;++i)assert(g.observe(false,0,0,8,34)==A::wait);
 for(int i=0;i<3;++i)assert(g.observe(true,1060,750,8,34)==A::wait);
 assert(g.observe(true,1060,750,8,34)==A::repair);
 for(int i=0;i<60;++i)assert(g.observe(true,1060,750,1068,784)==(i<5?A::wait:A::remember));
 int fixes=0;
 for(int i=0;i<600;++i)fixes+=g.observe(true,0,0,8,34)==A::repair;
 assert(fixes==3);
 for(int i=0;i<600;++i)assert(g.observe(true,960,720,968,754)!=A::repair);
 for(int i=0;i<600;++i)assert(g.observe(true,1500,1200,1508,1234)==A::wait);
}
