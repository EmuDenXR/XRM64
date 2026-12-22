// Called once at desktop context initialization, before the renderer caches GL
// state. Measure texelFetch itself: glReadPixels on the depth buffer can use a
// different UNORM conversion. Only enable the alternative on an exact match.
inline ::rmgxr::source_depth_mask::D24Sampling ProbeD24Sampling()
{
    using namespace ::rmgxr::source_depth_mask;
    D24Sampling result{};
    auto get = [&](GLenum key) { GLint value = 0; glGetIntegerv(key, &value); return value; };
    // Never interpret a client pointer as a PBO offset or read into a skipped row.
    for (GLenum key : {GL_PIXEL_PACK_BUFFER_BINDING, GL_PIXEL_UNPACK_BUFFER_BINDING,
                       GL_PACK_SKIP_ROWS, GL_PACK_SKIP_PIXELS, GL_PACK_SWAP_BYTES,
                       GL_UNPACK_SKIP_ROWS, GL_UNPACK_SKIP_PIXELS, GL_UNPACK_SWAP_BYTES,
                       GL_SAMPLER_BINDING, GL_SCISSOR_TEST, GL_RASTERIZER_DISCARD})
        if (get(key)) return result;

    const GLint program = get(GL_CURRENT_PROGRAM), vao = get(GL_VERTEX_ARRAY_BINDING);
    const GLint draw = get(GL_DRAW_FRAMEBUFFER_BINDING), read = get(GL_READ_FRAMEBUFFER_BINDING);
    const GLint texture = get(GL_TEXTURE_BINDING_2D), unit = get(GL_ACTIVE_TEXTURE) - GL_TEXTURE0;
    GLint viewport[4]{};
    glGetIntegerv(GL_VIEWPORT, viewport);
    const GLuint probe = glCreateProgram();
    if (!probe) return result;
    auto attach = [&](GLenum type, const char* source) {
        const GLuint shader = glCreateShader(type);
        if (!shader) return;
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        glAttachShader(probe, shader);
        glDeleteShader(shader);
    };
    attach(GL_VERTEX_SHADER, "#version 330 core\n"
           "void main(){vec2 v=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(v*2.-1.,0.,1.);}");
    attach(GL_FRAGMENT_SHADER, "#version 330 core\n"
           "uniform sampler2D src; out uvec4 codes; void main(){"
           "for(int i=0;i<4;++i) codes[i]=floatBitsToUint(texelFetch(src,ivec2(i,0),0).r);}");
    glLinkProgram(probe);
    GLint linked = 0;
    glGetProgramiv(probe, GL_LINK_STATUS, &linked);
    if (!linked) { glDeleteProgram(probe); return result; }

    GLuint fbo = 0, array = 0, images[2]{};
    glGenFramebuffers(1, &fbo);
    glGenVertexArrays(1, &array);
    glGenTextures(2, images);
    if (fbo && array && images[0] && images[1]) {
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glBindVertexArray(array);
        glBindTexture(GL_TEXTURE_2D, images[0]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32UI, 1, 1, 0, GL_RGBA_INTEGER, GL_UNSIGNED_INT, nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, images[0], 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
            glUseProgram(probe);
            glUniform1i(glGetUniformLocation(probe, "src"), unit);
            glViewport(0, 0, 1, 1);
            glBindTexture(GL_TEXTURE_2D, images[1]);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            auto matches = [&](const GLfloat (&values)[4], bool packed) {
                GLuint codes[4]{};
                for (int i = 0; i < 4; ++i) codes[i] = D24Code(values[i]) << 8;
                if (packed)
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH24_STENCIL8, 4, 1, 0,
                                 GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, codes);
                else
                    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, 4, 1, 0,
                                 GL_DEPTH_COMPONENT, GL_FLOAT, values);
                glDrawArrays(GL_TRIANGLES, 0, 3);
                GLuint samples[4]{};
                glReadPixels(0, 0, 1, 1, GL_RGBA_INTEGER, GL_UNSIGNED_INT, samples);
                for (int i = 0; i < 4; ++i) {
                    const GLfloat expected = ReciprocalD24(values[i]);
                    if (std::memcmp(&samples[i], &expected, sizeof(expected))) return false;
                }
                return true;
            };
            // Control samples followed by depths where the two conversions differ.
            result.depth = matches({.625f, .6875f, .875f, .9375f}, false);
            result.depthStencil = matches({.5f, .25f, .375f, .8125f}, true);
        }
        glBindTexture(GL_TEXTURE_2D, texture);
        glBindVertexArray(vao);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, draw);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, read);
        glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
        glUseProgram(program);
    }
    glDeleteFramebuffers(1, &fbo);
    glDeleteVertexArrays(1, &array);
    glDeleteTextures(2, images);
    glDeleteProgram(probe);
    return result;
}
