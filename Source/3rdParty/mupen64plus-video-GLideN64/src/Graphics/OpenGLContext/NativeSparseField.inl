// Owned current-frame POINT data, never an image or a retained draw callback.
// Complete the field before the first world/HUD draw so one same-tick motion
// estimate and one immutable orientation serve both eyes.
inline GLuint gSparseFieldProgram=0,gSparseFieldVao=0;
struct SparseFieldUniforms{GLint source=-1,grid=-1,lens=-1,roll=-1,orientation=-1,marks=-1,colours=-1,eye=-1;};
inline SparseFieldUniforms gSparseFieldUniforms;
struct SparseFieldMark{std::array<float,4>position{},colour{};};
inline std::vector<SparseFieldMark>gSparseFieldMarks;
inline sparse_motion::Tracker gSparseFieldMotion;
inline sparse_sky::Grid gSparseFieldGrid{};
inline unsigned gSparseFieldWidth=0,gSparseFieldHeight=0,gSparseFieldMissing=0;
inline std::uint64_t gSparseFieldSerial=0;
inline bool gSparseFieldSeen=false;
inline bool SparseFieldRequested(){static const bool requested=[](){const char*f=std::getenv("RMG_XR_EXPERIMENTAL_SPARSE_FIELD");return f&&f[0]=='1';}();return requested;}
inline void DestroySparseField(){
 if(gSparseFieldProgram)glDeleteProgram(gSparseFieldProgram);if(gSparseFieldVao)glDeleteVertexArrays(1,&gSparseFieldVao);gSparseFieldProgram=gSparseFieldVao=0;gSparseFieldUniforms={};gSparseFieldMarks.clear();gSparseFieldMotion.Reset();gSparseFieldWidth=gSparseFieldHeight=gSparseFieldMissing=0;gSparseFieldSeen=false;
}
inline const char*SparseFieldVertex(){return R"GLSL(#version 330 core
uniform vec4 marks[64],colours[64],grid,lens,source,roll;
uniform vec4 eye[4],orientation[4];out vec4 starColour;
void main(){
 int copies=int(grid.w),mark=gl_InstanceID/copies,copy=gl_InstanceID%copies,tile=copy/4,side=int(grid.z);
 vec4 m=marks[mark];vec2 p=m.xy-roll.zw;
 vec2 canonical=vec2(roll.x*p.x+roll.y*p.y,-roll.y*p.x+roll.x*p.y);
 vec2 square=2.0*(fract(canonical/source.xy)+vec2(tile%side,tile/side))/grid.z-1.0;
 vec2 disk=vec2(0.0);if(max(abs(square.x),abs(square.y))>1e-8){float r,theta;if(abs(square.x)>abs(square.y)){r=square.x;theta=.785398163397*square.y/square.x;}else{r=square.y;theta=1.57079632679-.785398163397*square.x/square.y;}disk=r*vec2(cos(theta),sin(theta));}
 float radius2=clamp(dot(disk,disk),0.0,1.0);vec3 normal=normalize(vec3(disk*sqrt(2.0-radius2),1.0-radius2));
 float a=1.0/(1.0+normal.z);vec3 tangent=vec3(1.0-normal.x*normal.x*a,-normal.x*normal.y*a,-normal.x),bitangent=vec3(-normal.x*normal.y*a,1.0-normal.y*normal.y*a,-normal.y);
 vec2 corner=vec2((gl_VertexID&1)==0?-1:1,(gl_VertexID&2)==0?-1:1);
 vec2 offset=corner*m.zw/source.xy*lens.xy;
 vec3 d=normal+offset.x*tangent+offset.y*bitangent;
 int symmetry=copy%4;if(symmetry==1)d.xz=-d.xz;else if(symmetry==2)d.yz=-d.yz;else if(symmetry==3)d.xy=-d.xy;
 d=(mat4(orientation[0],orientation[1],orientation[2],orientation[3])*vec4(d,0.0)).xyz;
 vec4 clip=mat4(eye[0],eye[1],eye[2],eye[3])*vec4(d,0.0);
 gl_Position=vec4(clip.xy,.9999*clip.w,clip.w);starColour=colours[mark];
}
)GLSL";}
inline bool CreateSparseField(){
 if(gSparseFieldProgram)return true;
 const char*fragment="#version 330 core\nin vec4 starColour;out vec4 c;void main(){c=starColour;}";
 GLuint shaders[2]{};bool okay=true;
 for(unsigned i=0;i<2;++i){shaders[i]=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*s=i?fragment:SparseFieldVertex();glShaderSource(shaders[i],1,&s,nullptr);glCompileShader(shaders[i]);GLint status=0;glGetShaderiv(shaders[i],GL_COMPILE_STATUS,&status);okay&=status!=0;}
 if(okay){gSparseFieldProgram=glCreateProgram();for(auto shader:shaders)glAttachShader(gSparseFieldProgram,shader);glLinkProgram(gSparseFieldProgram);GLint status=0;glGetProgramiv(gSparseFieldProgram,GL_LINK_STATUS,&status);okay=status!=0;}
 for(auto shader:shaders)if(shader)glDeleteShader(shader);
 if(!okay){DestroySparseField();return false;}gSparseFieldUniforms={glGetUniformLocation(gSparseFieldProgram,"source"),glGetUniformLocation(gSparseFieldProgram,"grid"),glGetUniformLocation(gSparseFieldProgram,"lens"),glGetUniformLocation(gSparseFieldProgram,"roll"),glGetUniformLocation(gSparseFieldProgram,"orientation"),glGetUniformLocation(gSparseFieldProgram,"marks"),glGetUniformLocation(gSparseFieldProgram,"colours"),glGetUniformLocation(gSparseFieldProgram,"eye")};glGenVertexArrays(1,&gSparseFieldVao);if(!gSparseFieldVao){DestroySparseField();return false;}return true;
}
inline bool QueueSparseField(const sparse_sky::Grid&grid,const sparse_sky::Dispatch&mark){
 if(!SparseFieldRequested()||!grid.Instances()||!EnsureTargets()||!gNativeCamera||!gExternalTargets||!CreateSparseField()||gSparseFieldMarks.size()>=4096)return false;
 for(float v:mark.centre)if(!std::isfinite(v))return false;for(float v:mark.colour)if(!std::isfinite(v)||v<0||v>1)return false;
 for(float v:mark.extent)if(!std::isfinite(v)||v<=0||v>2)return false;
 if(gSparseFieldWidth!=VI.width||gSparseFieldHeight!=VI.height){gSparseFieldMarks.clear();gSparseFieldMotion.Reset();gSparseFieldWidth=VI.width;gSparseFieldHeight=VI.height;}
 if(!gSparseFieldMarks.empty()&&gSparseFieldSerial!=gDirectSerial){gSparseFieldMarks.clear();gSparseFieldMotion.Reset();}
 gSparseFieldSerial=gDirectSerial;gSparseFieldGrid=grid;gSparseFieldSeen=true;
 gSparseFieldMarks.push_back({{mark.centre[0],mark.centre[1],mark.extent[0],mark.extent[1]},mark.colour});return true;
}
inline void FlushSparseField(){
 if(gSparseFieldMarks.empty())return;
 if(!EnsureTargets()||gSparseFieldSerial!=gDirectSerial||!gNativeCamera||!gExternalTargets||!ClearTargetsIfNeeded()){gSparseFieldMarks.clear();gSparseFieldMotion.Reset();return;}
 std::vector<sparse_motion::Point>points;points.reserve(gSparseFieldMarks.size());
 for(const auto&m:gSparseFieldMarks){std::uint32_t colour=0;for(unsigned i=0;i<4;++i)colour=(colour<<8)|std::uint32_t(std::lround(m.colour[i]*255));points.push_back({m.position[0],m.position[1],colour});}
 const auto fit=gSparseFieldMotion.Update(points);const auto transform=gSparseFieldMotion.Transform();const unsigned side=std::max(1U,unsigned(std::lround(std::sqrt(gSparseFieldGrid.Instances()/4.f)))),copies=side*side*4;const auto orientation=::rmgxr::sparse_sphere::Rotation(transform,float(gSparseFieldWidth),float(gSparseFieldHeight),gSparseFieldGrid.columns,gSparseFieldGrid.rows);
 const float angle=gSparseFieldMotion.Angle(),pose[]{transform.c,transform.s,transform.x,transform.y},source[]{float(gSparseFieldWidth),float(gSparseFieldHeight),0,0},grid[]{float(gSparseFieldGrid.columns),float(gSparseFieldGrid.rows),float(side),float(copies)};
 {
  SkyGlState state;for(auto cap:SkyGlState::caps)glDisable(cap);glDepthMask(GL_FALSE);glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);glUseProgram(gSparseFieldProgram);glBindVertexArray(gSparseFieldVao);
  glUniform4fv(gSparseFieldUniforms.source,1,source);glUniform4fv(gSparseFieldUniforms.grid,1,grid);glUniform4fv(gSparseFieldUniforms.lens,1,gSparseFieldGrid.lens.data());glUniform4fv(gSparseFieldUniforms.roll,1,pose);
  glUniform4fv(gSparseFieldUniforms.orientation,4,orientation.data());
  for(unsigned start=0;start<gSparseFieldMarks.size();start+=64){const unsigned count=std::min(64U,unsigned(gSparseFieldMarks.size())-start);std::array<float,256>positions{},colours{};for(unsigned i=0;i<count;++i){std::copy(gSparseFieldMarks[start+i].position.begin(),gSparseFieldMarks[start+i].position.end(),positions.begin()+i*4);std::copy(gSparseFieldMarks[start+i].colour.begin(),gSparseFieldMarks[start+i].colour.end(),colours.begin()+i*4);}glUniform4fv(gSparseFieldUniforms.marks,count,positions.data());glUniform4fv(gSparseFieldUniforms.colours,count,colours.data());
   for(unsigned eye=0;eye<2;++eye){glBindFramebuffer(GL_DRAW_FRAMEBUFFER,gEyeFramebuffers[gRenderBank][eye]);glViewport(0,0,kEyeWidth,kEyeHeight);glUniform4fv(gSparseFieldUniforms.eye,4,gNativeClipFromGameView[eye].data());DrawSparseInstances(count*copies);}
  }
 }
 static unsigned logs=0;if(logs++<6||std::abs(angle)>.01f&&gDirectSerial%120==0)LOG(LOG_MINIMAL,"0.85A SPARSE-FIELD marks=%u matched=%u rms=%.3f roll=%.3f valid=%u copies=%u; equal-area sphere, rigid whole-field motion",unsigned(points.size()),fit.count,fit.rms,angle*57.2957795f,unsigned(fit.valid),copies);
 ++gDirectPairs;gFrameHasDraws=true;gSparseFieldMarks.clear();
}
inline void FinishSparseFieldFrame(bool newGameDraws=true){FlushSparseField();if(gSparseFieldSeen)gSparseFieldMissing=0;else if(newGameDraws&&++gSparseFieldMissing>=2)gSparseFieldMotion.Reset();gSparseFieldSeen=false;}
