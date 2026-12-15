#include "logic.h"
#include <cstdio>
int main(){
  for(int n=1;n<=100;n++){
    Level l(n); if(l.a.size()<5){printf("level %d too small\n",n);return 1;}
    for(bool moved=true;moved;){ moved=false; for(int i=0;i<(int)l.a.size();i++) if(!l.a[i].gone&&l.clear(i)){l.remove(i);moved=true;} }
    if(l.left()){printf("level %d unsolvable\n",n);return 1;}
  }
  puts("100 levels OK");
}
