
// This Setup is placed AFTER your real scene's setup

  // =====================================================================
  // FBO SETUP: Create framebuffer with color texture and depth renderbuffer
  // =====================================================================
  GLuint fboID, fboTextureID, fboRBOID;

  // Generate FBO
  glGenFramebuffers(1, &fboID);
  glBindFramebuffer(GL_FRAMEBUFFER, fboID);

  // Create color texture attachment
  glGenTextures(1, &fboTextureID);
  glBindTexture(GL_TEXTURE_2D, fboTextureID);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, fb_width, fb_height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTextureID, 0);

  // Create depth renderbuffer
  glGenRenderbuffers(1, &fboRBOID);
  glBindRenderbuffer(GL_RENDERBUFFER, fboRBOID);
  glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, fb_width, fb_height);
  glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, fboRBOID);

  // Check FBO completeness
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::cerr << "Framebuffer is not complete!" << std::endl;
    exit(EXIT_FAILURE);
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);



// You need a new piece of geometry for the screen filling quad
// Note, it's only in 2D

  // =====================================================================
  // SCREEN-FILLING QUAD: For post-processing pass
  // =====================================================================
  GLuint screenQuadVBO, screenQuadVAO;
  
  // Screen quad vertices: (position xy, texcoord xy)
  std::vector<float> screenQuadVertices = {
      // positions        // texCoords
      -1.0f,  1.0f,        0.0f, 1.0f,  // Top Left (V0)
      -1.0f, -1.0f,        0.0f, 0.0f,  // Bottom Left (V1)
      1.0f,  1.0f,        1.0f, 1.0f,  // Top Right (V2)
      1.0f, -1.0f,        1.0f, 0.0f   // Bottom Right (V3)
  };

  glGenBuffers(1, &screenQuadVBO);
  glBindBuffer(GL_ARRAY_BUFFER, screenQuadVBO);
  glBufferData(GL_ARRAY_BUFFER, screenQuadVertices.size() * sizeof(float), screenQuadVertices.data(), GL_STATIC_DRAW);
  glBindBuffer(GL_ARRAY_BUFFER, 0);

  glGenVertexArrays(1, &screenQuadVAO);
  glBindVertexArray(screenQuadVAO);
  glBindBuffer(GL_ARRAY_BUFFER, screenQuadVBO);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const GLvoid *)0);
  glEnableVertexAttribArray(1);
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const GLvoid *)(2 * sizeof(float)));
  glBindVertexArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);


// Setup your post-processing filter shader here

  // =====================================================================
  // GAMMA CORRECTION POST-PROCESSING SHADER
  // =====================================================================
  sivelab::GLSLObject gammaShader;
  gammaShader.addShader("vertexShader_screenQuad.glsl", sivelab::GLSLObject::VERTEX_SHADER);
  gammaShader.addShader("fragmentShader_gammaCorrection.glsl", sivelab::GLSLObject::FRAGMENT_SHADER);
  gammaShader.createProgram();

  GLuint gammaTextureID = gammaShader.createUniform("fboTexture");
  GLuint gammaGammaID = gammaShader.createUniform("gamma");

  float gammaValue = 2.2f;  // Standard gamma value





  // Loop until the user closes the window 
  while (!glfwWindowShouldClose(window)) {
    endFrameTime = glfwGetTime();
    timeDiff = endFrameTime - startFrameTime;
    startFrameTime = glfwGetTime();

    // Get current framebuffer size for FBO viewport
    glfwGetFramebufferSize(window, &fb_width, &fb_height);

    // =====================================================================
    // PASS 1: Render scene to FBO
    // =====================================================================
    glEnable(GL_DEPTH_TEST);
    glBindFramebuffer(GL_FRAMEBUFFER, fboID);  // <<<<<-----------
    glViewport(0, 0, fb_width, fb_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Render your initial scene!!!



    
    // =====================================================================
    // PASS 2: Render FBO texture to back buffer with gamma correction
    // =====================================================================
    glBindFramebuffer(GL_FRAMEBUFFER, 0);  // Bind default framebuffer (back buffer)
    glViewport(0, 0, fb_width, fb_height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Disable depth testing for the post-processing pass to ensure the
    // screen quad renders completely without depth conflicts with the
    // depth buffer from Pass 1 scene rendering
    glDisable(GL_DEPTH_TEST);
    
    gammaShader.activate();

    // Bind FBO color texture to texture unit 0
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, fboTextureID);
    glUniform1i(gammaTextureID, 0);

    // Set gamma value
    glUniform1f(gammaGammaID, gammaValue);

    // Draw screen-filling quad
    glBindVertexArray(screenQuadVAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);

    glBindTexture(GL_TEXTURE_2D, 0);

    gammaShader.deactivate();
    
    // Swap the front and back buffers
    glfwSwapBuffers(window);







// vertexShader_screenQuad.glsl
#version 410 core

layout (location = 0) in vec2 inPos;
layout (location = 1) in vec2 inTexCoords;

out vec2 vTexCoords;

void main()
{
    vTexCoords = inTexCoords;
    gl_Position = vec4(inPos, 0.0, 1.0);
}



// fragmentShader_gammaCorrection.glsl
#version 410 core

in vec2 vTexCoords;

out vec4 FragColor;

uniform sampler2D fboTexture;
uniform float gamma;

void main()
{
    vec4 texelColor = texture(fboTexture, vTexCoords);
    
    // Apply gamma correction: C_out = C_in^(1/gamma)
    vec3 correctedColor = pow(texelColor.rgb, vec3(1.0 / gamma));

    FragColor = vec4(correctedColor, texelColor.a);
}




Sobel
/////

vec2 texelSize = 1.0 / textureSize(fboTexture, 0); // uv space is normalized

vec3 c00 = texture(fboTexture, vTexCoords + texelSize * vec2(-1, -1)).rgb;
vec3 c01 = texture(fboTexture, vTexCoords + texelSize * vec2( 0, -1)).rgb;
vec3 c02 = texture(fboTexture, vTexCoords + texelSize * vec2( 1, -1)).rgb;

vec3 c10 = texture(fboTexture, vTexCoords + texelSize * vec2(-1,  0)).rgb;
vec3 c11 = texture(fboTexture, vTexCoords).rgb;
vec3 c12 = texture(fboTexture, vTexCoords + texelSize * vec2( 1,  0)).rgb;

vec3 c20 = texture(fboTexture, vTexCoords + texelSize * vec2(-1,  1)).rgb;
vec3 c21 = texture(fboTexture, vTexCoords + texelSize * vec2( 0,  1)).rgb;
vec3 c22 = texture(fboTexture, vTexCoords + texelSize * vec2( 1,  1)).rgb;

// sobel
vec3 gx =
    -1.0 * c00 +  1.0 * c02 +
    -2.0 * c10 +  2.0 * c12 +
    -1.0 * c20 +  1.0 * c22;

vec3 gy =
    -1.0 * c00 + -2.0 * c01 + -1.0 * c02 +
     1.0 * c20 +  2.0 * c21 +  1.0 * c22;

edge = sqrt(gx * gx + gy * gy);

FragColor = vec4(edge, texelColor.a);
