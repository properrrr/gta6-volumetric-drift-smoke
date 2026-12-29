// Apply preset after legacy keys so upgrading an old INI preserves tuning.
float preset=0,iterations=24;
g("Preset",preset,0,3);
g("SolverIterations",iterations,4,32);
n.iter=unsigned(iterations)&~1u;
g("IdleSeconds",n.o.veille,4,60);
b("Adaptive",n.o.adaptive);
b("CameraDiagnostics",n.diagnostics);
switch(int(preset)){
case 1:n.o.resolution=.45f;n.r.FineRaySteps=64;n.r.RenderDistance=45;n.iter=12;n.o.veille=9;n.r.FarStepScale=1.45f;n.o.adaptive=true;break;
case 2:n.o.resolution=.55f;n.r.FineRaySteps=80;n.r.RenderDistance=60;n.iter=16;n.o.veille=12;n.r.FarStepScale=1.2f;n.o.adaptive=true;break;
case 3:n.o.resolution=.667f;n.r.FineRaySteps=112;n.r.RenderDistance=80;n.iter=24;n.o.veille=20;n.r.FarStepScale=1;n.o.adaptive=false;break;
}
