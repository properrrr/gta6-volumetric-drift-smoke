// A box wholly outside one frustum plane cannot contribute to this camera.
inline bool outsideView(V lo,V hi,const Camera&cam,float distance){
 V d=(lo+hi)*.5f-cam.pos,h=(hi-lo)*.5f;
 auto outside=[&](V normal,float offset){
  return dot(normal,d)+std::abs(normal.x)*h.x+std::abs(normal.y)*h.y+std::abs(normal.z)*h.z+offset<-.25f;
 };
 V f=cam.avant,r=cam.droite*cam.px,u=cam.haut*cam.py;
 return outside(f,0)||outside(f*(-1),distance)||outside(f+r,0)||outside(f-r,0)||outside(f+u,0)||outside(f-u,0);
}
