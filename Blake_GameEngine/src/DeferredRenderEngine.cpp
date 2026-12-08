#include "DeferredRenderEngine.h"

DeferredRenderEngine::DeferredRenderEngine(std::string shaderPrefix, std::vector<std::string> geoModules, std::vector<std::string> lightingModules) :
  GeoPassShader(shaderPrefix + ".geo", (FRAG | VERT), geoModules),
  LightingPassShader(shaderPrefix + ".light", COMPUTE, lightingModules)
{
  logger = spdlog::get("deferred_render_engine");
  if (!logger)
  {
    logger = spdlog::stdout_color_mt("deferred_render_engine");
  }
  lightingFbo = 0;
  lightingOut = 0;

  if (debugging::checkOpenGLErrors())
  {
    exit(1);
  }
}

void DeferredRenderEngine::initialize(std::shared_ptr<SceneGraph> SceneGraph_ptr)
{
  // TODO: inputs for geo and light shaders
  glEnable(GL_CULL_FACE);
  glEnable(GL_DEPTH_TEST);

  GeoPassShader.AddInput("mpv");
  GeoPassShader.AddInput("objTransform");

  // Lighting pass is going to be raymarched? or maybe raytraced?
  // going to do radiance cascades + surfels I think?
  sceneGraph = SceneGraph_ptr;

  // TODO: remember to delete and resize on window change
  GLint dims[4];
  glGetIntegerv(GL_VIEWPORT, dims);
  spdlog::info("viewport: {} {} {} {}", dims[0], dims[1], dims[2], dims[3]);

  gbuffer.Create(dims[2], dims[3]);

  glGenFramebuffers(1, &lightingFbo);
  glBindFramebuffer(GL_FRAMEBUFFER, lightingFbo);
  rendering::makeTex2D(gbuffer.width, gbuffer.height, lightingOut, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_COLOR_ATTACHMENT0);
  spdlog::info("lightingFbo status: 0x{:x}", glCheckFramebufferStatus(GL_FRAMEBUFFER));

  uploadVolumeData();

  LightingPassShader.AddInput("cameraPosition");
  LightingPassShader.AddInput("invViewProj");
}

void DeferredRenderEngine::uploadVolumeData()
{
  /*
  TODO: this might be better in the scene graph since the AABBs will need to be in the scene graph

  for now, going to just check all of them?


  */
  std::vector<glm::vec4> points;
  std::vector<uint32_t> offsets;
  std::vector<uint32_t> adjacency;
  std::vector<glm::uvec4> ranges;
  std::vector<gpu::AABB> boundingBoxes;
  logger->info("Loading {} volumes", volumes.size());
  // upload all volumes in the scene graph in shader storage buffer object
  for (const auto& v : volumes)
  {
    uint32_t points_start = points.size();
    uint32_t points_count = v->points.size();
    uint32_t offset_base = offsets.size();
    uint32_t adjacency_base = adjacency.size();
    points.insert(points.end(), v->points.begin(), v->points.end());

    // TODO: these need to be shifted properly for when there is more than one volume present
    offsets.insert(offsets.end(), v->offsets.begin(), v->offsets.end());
    adjacency.insert(adjacency.end(), v->adjacency.begin(), v->adjacency.end());
    ranges.push_back(glm::uvec4(points_start, points_count, offset_base, adjacency_base));

    boundingBoxes.push_back(gpu::AABB{ // TODO: these will not get loaded here - they will be loaded by the BVH builder since these are BVH nodes
      .min = glm::vec4(v->aabb_min, 0),
      .max = glm::vec4(v->aabb_max, 0)
    });
    // TODO: also going to need AABB for each in the scene graph
  }

  // upload data
  LightingPassShader.LoadSSBO("Points", points);
  LightingPassShader.LoadSSBO("Offsets", offsets);
  LightingPassShader.LoadSSBO("Adjacency", adjacency);
  LightingPassShader.LoadSSBO("Ranges", ranges);
  LightingPassShader.LoadSSBO("BoundingBoxes", boundingBoxes);

}

void DeferredRenderEngine::RenderFrame(double Delta)
{
  RenderQueue = sceneGraph->GetAllObjects();
  if (!RenderCamera)
  {
    logger->error("No camera selected!");
    return;
  }
  glm::mat4 view_projection = RenderCamera->BuildCameraMatrix();

  // geometry pass first
  glBindFramebuffer(GL_FRAMEBUFFER, gbuffer.fbo);
  glViewport(0, 0, gbuffer.width, gbuffer.height);
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glClearColor(0.f, 0.f, 0.f, 0.f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  GeoPassShader.Use();
  GeoPassShader.SetInput("mpv", view_projection);

  for (const auto& obj : RenderQueue)
  {
    if (!obj)
    {
      logger->error("Bad pointer to game object!");
      continue;
    }
    auto shape = obj->getShape();
    bindTex(shape->getTexture());

    glBindVertexArray(shape->getVAO());
    // bind texture if we have it

    glm::mat4 model_matrix = obj->getModel();
    GeoPassShader.SetInput("objTransform", model_matrix);

    glDrawArrays(GL_TRIANGLES, 0, shape->getVertexCount());
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  // then lighting pass
  // bind gbuffer
  LightingPassShader.Use();
  LightingPassShader.SetInput("invViewProj", glm::inverse(view_projection));
  LightingPassShader.SetInput("cameraPosition", RenderCamera->GetPosition());

  // gBuffer
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, gbuffer.albedo);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, gbuffer.normal);
  glActiveTexture(GL_TEXTURE2);
  glBindTexture(GL_TEXTURE_2D, gbuffer.depth);
  LightingPassShader.SetInput("gAlbedo", 0);
  LightingPassShader.SetInput("gNormal", 1);
  LightingPassShader.SetInput("gDepth", 2);
  LightingPassShader.SetInput("numVolumes", static_cast<int>(volumes.size()));


  glBindImageTexture(0, lightingOut, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA8);

  // dispatch compute shader
  GLuint x = (gbuffer.width + 15) / 16;
  GLuint y = (gbuffer.height + 15) / 16;
  GLuint z = 1;
  glDispatchCompute(x, y, z);

  glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT);


  // get it on screen
  glBindFramebuffer(GL_READ_FRAMEBUFFER, lightingFbo);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);


  // this is bad.
  glBlitFramebuffer(0, 0, gbuffer.width, gbuffer.height, 0, 0, gbuffer.width, gbuffer.height, GL_COLOR_BUFFER_BIT, GL_NEAREST);


  for (int i = 2; i >= 0; --i) {
    glActiveTexture(GL_TEXTURE0 + i);
    glBindTexture(GL_TEXTURE_2D, 0);
  }
  // done
  glBindVertexArray(0);
  glUseProgram(0);


}
