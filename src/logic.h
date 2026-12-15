#pragma once
#include <vector>
#include <map>
#include <random>
#include <cstdlib>
#include <utility>
using Cell = std::pair<int,int>;               // hex axial (q,r)
const Cell DIR[6]={{1,0},{0,1},{-1,1},{-1,0},{0,-1},{1,-1}};
struct Arrow { std::vector<Cell> c; int d; bool gone=false; };  // c: tail..head
struct Level {
  int R; std::vector<Arrow> a; std::map<Cell,int> occ;
  bool in(Cell p) const { return std::abs(p.first)<=R && std::abs(p.second)<=R && std::abs(p.first+p.second)<=R; }
  static Cell add(Cell p,int d){ return {p.first+DIR[d].first,p.second+DIR[d].second}; }
  bool clear(int i) const {
    for(Cell p=add(a[i].c.back(),a[i].d); in(p); p=add(p,a[i].d)) if(occ.count(p)) return false;
    return true;
  }
  void remove(int i){ a[i].gone=true; for(auto&p:a[i].c) occ.erase(p); }
  int left() const { int n=0; for(auto&x:a) n+=!x.gone; return n; }
  // Each new arrow's exit ray avoids all earlier arrows, so reverse order always solves it.
  explicit Level(int n): R(3+n/16) {
    std::mt19937 g(7919u*n+13);
    for(int t=0;t<6000;t++){
      Cell h{int(g()%(2*R+1))-R,int(g()%(2*R+1))-R}; int d=g()%6; Cell k=add(h,(d+3)%6);
      if(!in(h)||!in(k)||occ.count(h)||occ.count(k)) continue;
      std::map<Cell,int> ray; bool ok=true;
      for(Cell p=add(h,d); in(p); p=add(p,d)){ if(occ.count(p)) ok=false; ray[p]=1; }
      if(!ok) continue;
      std::vector<Cell> c{h,k}; size_t len=2+g()%5;
      while(c.size()<len){
        std::vector<Cell> o;
        for(int e=0;e<6;e++){ Cell p=add(c.back(),e); bool used=false; for(auto&q:c) used|=q==p;
          if(in(p)&&!used&&!occ.count(p)&&!ray.count(p)) o.push_back(p); }
        if(o.empty()) break; c.push_back(o[g()%o.size()]);
      }
      for(auto&p:c) occ[p]=(int)a.size();
      a.push_back({{c.rbegin(),c.rend()},d});
    }
  }
};
