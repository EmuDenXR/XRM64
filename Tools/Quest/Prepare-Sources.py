"""Prepare isolated Android source manifests; never edit desktop sources."""
from pathlib import Path
import re, shutil, sys
repo = Path(__file__).resolve().parents[2]
out = Path(sys.argv[1]).resolve()
out.mkdir(parents=True, exist_ok=True)
core = repo / 'Source/3rdParty/mupen64plus-core'
make = (core/'projects/unix/Makefile').read_text(encoding='utf-8')
part = make.split('# list of required source files for compilation',1)[1].split('# xxhash',1)[0]
sources = re.findall(r'\$\(SRCDIR\)/([\w/]+\.c)', part)
sources += ['osal/dynamiclib_unix.c','osal/files_unix.c','device/r4300/new_dynarec/new_dynarec.c','device/r4300/new_dynarec/arm64/linkage_arm64.S']
paths = ['src/'+x for x in sources] + ['subprojects/md5/md5.c','subprojects/minizip/ioapi.c','subprojects/minizip/unzip.c','subprojects/minizip/zip.c']
(repo/'Platforms/Quest/CoreSources.cmake').write_text('set(CORE_SOURCES\n'+''.join('  '+x+'\n' for x in paths)+')\n', encoding='utf-8')
src=repo/'Source/3rdParty/mupen64plus-video-GLideN64'
mirror=out/'glide'
shutil.copytree(src, mirror, dirs_exist_ok=True, ignore=shutil.ignore_patterns('.git'))
p=mirror/'src/CMakeLists.txt'
s=p.read_text(encoding='utf-8')
a=s.index('# run script to generate Revision.h')
b=s.index('project( GLideN64 )', a)
s=s[:a]+'''set(PATH_REVISION "${CMAKE_CURRENT_BINARY_DIR}/inc/Revision.h")
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/inc")
file(WRITE "${PATH_REVISION}" "// Quest isolated build\\n")
include_directories("${CMAKE_CURRENT_BINARY_DIR}/inc")
'''+s[b:]
p.write_text(s,encoding='utf-8')
loader=mirror/'src/Graphics/OpenGLContext/GLFunctions.cpp'
s=loader.read_text(encoding='utf-8')
needle='GL_GET_PROC_ADR(PFNGLSHADERSOURCEPROC, ShaderSource);'
if s.count(needle)!=1:raise SystemExit('Unexpected GL shader loader layout')
s=s.replace(needle,needle+'\n\textern void RMGXRQuestShaderSource(GLuint, GLsizei, const GLchar*const*, const GLint*);\n\tptrShaderSource=RMGXRQuestShaderSource;')
for kind,signature in [('DrawArrays','GLenum, GLint, GLsizei'),('DrawElements','GLenum, GLsizei, GLenum, const void*')]:
    needle='GL_GET_PROC_ADR(PFNGL'+kind.upper()+'PROC, '+kind+');'
    if s.count(needle)!=1:raise SystemExit('Unexpected draw loader layout: '+kind)
    s=s.replace(needle,needle+'\n\textern void RMGXRQuest'+kind+'('+signature+');\n\tptr'+kind+'=RMGXRQuest'+kind+';')
loader.write_bytes(s.encode('utf-8'))
# Adreno GLES uses framebuffer-fetch, unlike the desktop dual-source blender.
# HUD sprites must expose raw combiner alpha instead of N64 destination coverage.
# Keep explicit opaque source-copy and depth-model coverage modes intact.
hud=mirror/'src/Graphics/OpenGLContext/NativeHudDraw.inl'
s=hud.read_text(encoding='utf-8')
needle='sourceColorCopy?2:coverage?3:preserveAlpha?1:0'
if s.count(needle)!=1:raise SystemExit('Unexpected HUD alpha selection layout')
hud.write_bytes(s.replace(needle,'sourceColorCopy?2:coverage?3:1 /* Quest natural HUD alpha */').encode('utf-8'))
print(mirror)
