// Camera rotation order 2 (ZXY), radians. FOV in degrees. Reverse Z as in upstream essai.cpp.
struct Pose {V rot{}; float fov=0,nearZ=.1f,farZ=5000;bool valid=false;};
inline bool projectPose(const Pose&p,V pos,float aspect,Camera&c){
 if(!p.valid||!bon(pos)||!bon(p.rot)||!(p.fov>1&&p.fov<179&&aspect>.1f&&aspect<10))return false;
 constexpr float rad=0.017453292519943295f;
 float pitch=p.rot.x,roll=p.rot.y,yaw=p.rot.z;
 V right{std::cos(yaw),std::sin(yaw),0};
 V forward{-right.y*std::cos(pitch),right.x*std::cos(pitch),std::sin(pitch)};
 V up=cross(right,forward);
 c.pos=pos;c.avant=forward;c.droite=right*std::cos(roll)-up*std::sin(roll);c.haut=cross(c.droite,forward);
 c.py=1/std::tan(p.fov*.5f*rad);c.px=c.py/aspect;
 float n=p.nearZ>.001f&&p.nearZ<10?p.nearZ:.1f;
 float f=p.farZ>10&&p.farZ<1e7f?p.farZ:5000.f;
 c.a=n*f/(f-n);c.b=-n/(f-n);return true;
}
inline bool wheelUV(const Camera&c,V point,float&u,float&v){
 V d=point-c.pos;float z=dot(d,c.avant);
 if(!(z>.01f))return false;
 u=.5f+.5f*c.px*dot(d,c.droite)/z;
 v=.5f-.5f*c.py*dot(d,c.haut)/z;
 return std::isfinite(u)&&std::isfinite(v);
}
