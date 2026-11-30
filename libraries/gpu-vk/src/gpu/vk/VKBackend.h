//
//  Created by Bradley Austin Davis on 2016/08/07
//  Adapted for Vulkan in 2022-2025 by dr Karol Suprynowicz.
//  Copyright 2013-2018 High Fidelity, Inc.
//  Copyright 2023-2025 Overte e.V.
//
//  Distributed under the Apache License, Version 2.0.
//  See the accompanying file LICENSE or http://www.apache.org/licenses/LICENSE-2.0.html
//  SPDX-License-Identifier: Apache-2.0
//

#ifndef hifi_gpu_vk_VKBackend_h
#define hifi_gpu_vk_VKBackend_h

#include <assert.h>
#include <functional>
#include <memory>
#include <bitset>
#include <queue>
#include <utility>
#include <list>
#include <array>

#include <gpu/Forward.h>
#include <gpu/Context.h>
#include <shaders/Shaders.h>

#include <vk/Config.h>
#include <vk/Context.h>
#include <vk/VulkanDebug.h>
#include <vulkan/vulkan_core.h>
#include <glad/glad.h>

#include "VKForward.h"
#include "VKPipelineCache.h"
#include "../../../../vk/src/vk/Context.h"

//#define GPU_STEREO_TECHNIQUE_DOUBLED_SMARTER
#define GPU_STEREO_TECHNIQUE_INSTANCED

// Let these be configured by the one define picked above
#ifdef GPU_STEREO_TECHNIQUE_DOUBLED_SIMPLE
#define GPU_STEREO_DRAWCALL_DOUBLED
#endif

#ifdef GPU_STEREO_TECHNIQUE_DOUBLED_SMARTER
#define GPU_STEREO_DRAWCALL_DOUBLED
#define GPU_STEREO_CAMERA_BUFFER
#endif

#ifdef GPU_STEREO_TECHNIQUE_INSTANCED
#define GPU_STEREO_DRAWCALL_INSTANCED
#define GPU_STEREO_CAMERA_BUFFER
#endif

namespace gpu { namespace vk {

class VKAttachmentTexture;

static const int MAX_NUM_UNIFORM_BUFFERS = 14; // There's also camera buffer at slot 15

static const int32_t MIN_REQUIRED_TEXTURE_IMAGE_UNITS = 16;
static const int32_t MIN_REQUIRED_COMBINED_UNIFORM_BLOCKS = 70;
static const int32_t MIN_REQUIRED_COMBINED_TEXTURE_IMAGE_UNITS = 48;
static const int32_t MIN_REQUIRED_UNIFORM_BUFFER_BINDINGS = 36;
static const int32_t MIN_REQUIRED_UNIFORM_LOCATIONS = 1024;

static const int MAX_NUM_RESOURCE_BUFFERS = 16;
static const int MAX_NUM_RESOURCE_TEXTURES = 16;

class VKInputFormat : public GPUObject {
public:
    static VKInputFormat* sync(const Stream::Format& inputFormat);

    VKInputFormat();
    ~VKInputFormat();

    std::string key;
};

class VKBackend : public Backend, public std::enable_shared_from_this<VKBackend> {
    // Context Backend static interface required
    friend class gpu::Context;

    static void init();
    static BackendPointer createBackend();

protected:
    static const uint INVALID_SAVED_CAMERA_SLOT = (uint)-1;

    class FrameData;
    // Allows for correction of the camera pose to account for changes
    // between the time when a was recorded and the time(s) when it is
    // executed
    // Prev is the previous correction used at previous frame
    struct PresentFrame {
        mat4 correction;
        mat4 correctionInverse;
        mat4 unflippedCorrection;
        mat4 flippedCorrection;
        bool mirrorViewCorrection { false };
    };

    struct UniformStageState;

    struct TransformStageState {
#ifdef GPU_STEREO_CAMERA_BUFFER
        struct Cameras {
            TransformCamera _cams[2];

            Cameras(){};
            Cameras(const TransformCamera& cam) { _cams[0] = cam; };
            Cameras(const TransformCamera& camL, const TransformCamera& camR) {
                _cams[0] = camL;
                _cams[1] = camR;
            };
        };

        using CameraBufferElement = Cameras;
#else
        using CameraBufferElement = TransformCamera;
#endif
        using TransformCameras = std::vector<CameraBufferElement>;

        struct ViewProjectionState {
            Transform _view;
            Transform _correctedView;
            Transform _previousCorrectedView;
            Mat4 _projection;
            Mat4 _previousProjection;
            bool _viewIsCamera;

            void copyExceptPrevious(const ViewProjectionState& other) {
                _view = other._view;
                _correctedView = other._correctedView;
                _projection = other._projection;
                _viewIsCamera = other._viewIsCamera;
            }
        };

        struct SaveTransform {
            ViewProjectionState _state;
            size_t _cameraOffset { INVALID_OFFSET };
        };

        TransformCamera _camera;
        TransformCameras _cameras;
        std::array<SaveTransform, gpu::Batch::MAX_TRANSFORM_SAVE_SLOT_COUNT> _savedTransforms;

        mutable std::map<std::string, VkDeviceSize> _drawCallInfoOffsets;

        //uint32_t _objectBufferTexture{ 0 };
        size_t _cameraUboSize{ 0 };
        ViewProjectionState _viewProjectionState;
        uint _currentSavedTransformSlot { INVALID_SAVED_CAMERA_SLOT };
        bool _skybox{ false };
        Transform _view;
        PresentFrame _presentFrame;
        bool _viewCorrectionEnabled{ true };
        // This is set by frame player to override camera correction setting
        bool _viewCorrectionEnabledForFramePlayer{ false };

        struct Jitter {
            std::vector<Vec2> _offsetSequence;
            Vec2 _offset { 0.0f };
            float _scale { 0.f };
            unsigned int _currentSampleIndex { 0 };
            bool _isEnabled { false };
        };

        Jitter _projectionJitter;
        Vec4i _viewport{ 0, 0, 1, 1 };
        Vec2 _depthRange{ 0.0f, 1.0f };
        bool _invalidView{ false };
        bool _invalidProj{ false };
        bool _invalidViewport{ false };

        bool _enabledDrawcallInfoBuffer{ false };

        using Pair = std::pair<size_t, size_t>;
        using List = std::list<Pair>;
        List _cameraOffsets;
        mutable List::const_iterator _camerasItr;
        mutable size_t _currentCameraOffset{ INVALID_OFFSET };

        void pushCameraBufferElement(const StereoState& stereo, const StereoState& prevStereo, TransformCameras& cameras) const;
        void preUpdate(size_t commandIndex, const StereoState& stereo, const StereoState& prevStereo, Vec2u framebufferSize);
        void update(size_t commandIndex, const StereoState& stereo, VKBackend::UniformStageState &uniform, FrameData &currentFrame) const;
        void bindCurrentCamera(int stereoSide, VKBackend::UniformStageState &uniform, FrameData &currentFrame) const;
    } _transform;

    void preUpdateTransform();
    void transferTransformState(const Batch& batch);

protected:
    struct InputStageState {
        bool _invalidFormat { true };
        bool _lastUpdateStereoState { false };
        FormatReference _format { GPU_REFERENCE_INIT_VALUE };
        std::string _formatKey;

        typedef std::bitset<MAX_NUM_ATTRIBUTES> ActivationCache;
        ActivationCache _attributeActivation { 0 };

        typedef std::bitset<MAX_NUM_INPUT_BUFFERS> BuffersState;

        BuffersState _invalidBuffers { 0 };
        BuffersState _attribBindingBuffers { 0 };

        std::array<BufferReference, MAX_NUM_INPUT_BUFFERS> _buffers;
        std::array<Offset, MAX_NUM_INPUT_BUFFERS> _bufferOffsets;
        std::array<Offset, MAX_NUM_INPUT_BUFFERS> _bufferStrides;
        std::array<VkBuffer, MAX_NUM_INPUT_BUFFERS> _bufferVBOs;

        BufferReference _indexBuffer;
        Offset _indexBufferOffset { 0 };
        Type _indexBufferType { UINT32 };

        BufferReference _indirectBuffer;
        Offset _indirectBufferOffset { 0 };
        Offset _indirectBufferStride { 0 };

        uint32_t _defaultVAO { 0 };

        void reset();
    } _input;

    void resetInputStage();

    struct UniformStageState {
        struct BufferState {
            BufferReference buffer{};
            uint32_t offset{ 0 }; // VKTODO: Vulkan uses 64-bit offset and size
            uint32_t size{ 0 }; // VKTODO

            BufferState& operator=(const BufferState& other) = delete;
            void reset() {
                gpu::reset(buffer);
                offset = 0;
                size = 0;
            }
        };

        // MAX_NUM_UNIFORM_BUFFERS-1 is the max uniform index BATCHES are allowed to set, but
        // MIN_REQUIRED_UNIFORM_BUFFER_BINDINGS is used here because the backend sets some
        // internal UBOs for things like camera correction
        std::array<BufferState, MIN_REQUIRED_UNIFORM_BUFFER_BINDINGS> _buffers;
    } _uniform;

    void updateVkDescriptorWriteSetsUniform(const Cache::PipelineLayout &layout,
                                            std::vector<VkWriteDescriptorSet> &oldSets,
                                            std::vector<VkDescriptorBufferInfo> &oldBufferInfos,
                                            bool hasPipelineChanged);
    void releaseUniformBuffer(uint32_t slot);
    void resetUniformStage();

    struct ResourceStageState {
        struct TextureState {
            TexturePointer texture{};
            TextureState& operator=(const TextureState& other) = delete;
            void reset() {
                texture.reset();
            }
        };
        struct BufferState {
            BufferReference buffer{};
            BufferState& operator=(const BufferState& other) = delete;
            void reset() {
                gpu::reset(buffer);
            }
        };
        std::array<BufferState, MAX_NUM_RESOURCE_BUFFERS> _buffers{};
        std::array<TextureState, MAX_NUM_RESOURCE_TEXTURES> _textures{};
    } _resource;

    void updateVkDescriptorWriteSetsTexture(const Cache::PipelineLayout &layout,
                                            std::vector<VkWriteDescriptorSet> &oldSets,
                                            std::vector<VkDescriptorImageInfo> &oldImageInfos,
                                            bool hasPipelineChanged);

    void bindResourceTexture(uint32_t slot, const TexturePointer& texture);
    void releaseResourceTexture(uint32_t slot);
    void resetTextureStage();

    void updateVkDescriptorWriteSetsStorage(const Cache::PipelineLayout &layout,
                                            std::vector<VkWriteDescriptorSet> &oldSets,
                                            std::vector<VkDescriptorBufferInfo> &oldBufferInfos,
                                            bool hasPipelineChanged);
    void releaseResourceBuffer(uint32_t slot);
    void resetResourceStage();

    // VKTODO
    /*struct OutputStageState {
        FramebufferReference _framebuffer{};
        int _drawFBO{ 0 };
    } _output;*/

    // VKTODO
    struct QueryStageState {
        uint32_t _rangeQueryDepth{ 0 };
    } _queryStage;

    void resetQueryStage();

    VkRenderPass _currentVkRenderPass{ VK_NULL_HANDLE };
    gpu::FramebufferReference _currentFramebuffer{ nullptr }; // Framebuffer used in currently happening render pass
    VkFramebuffer _currentVkFramebuffer{ VK_NULL_HANDLE }; // Framebuffer used in currently happening render pass
    bool _hasFramebufferChanged {false}; // Set to true when batch calls setFramebuffer command. Used to end render pass and update input image layouts.
    // Checks if renderpass change is needed and changes it if required
    void updateRenderPass();
    void updateAttachmentLayoutsAfterRenderPass();
    void resetRenderPass();

    // Contains objects that are created per frame and need to be deleted after the frame is rendered
    class FrameData {
    public:
        std::vector<VkBufferMemoryBarrier> bufferBarriers;

        std::vector<VkDescriptorSet> uniformDescriptorSets;
        std::vector<VkDescriptorSet> textureDescriptorSets;
        std::vector<VkDescriptorSet> storageDescriptorSets;
        VkDescriptorPool _descriptorPool;
        std::vector<std::shared_ptr<gpu::Buffer>> _buffers;
        std::vector<VkRenderPass> _renderPasses;  // VKTODO: add a lock? It depends on how we do transfer thread

        std::shared_ptr<gpu::Buffer> _objectBuffer;
        std::shared_ptr<gpu::Buffer> _cameraBuffer;
        std::shared_ptr<gpu::Buffer> _drawCallInfoBuffer;

        std::shared_ptr<gpu::Buffer> _glUniformBuffer; // Contains data from glUniform... calls
        std::vector<uint8_t> _glUniformData;
        std::unordered_map<int, size_t> _glUniformOffsetMap;
        size_t _glUniformBufferPosition {0}; // Position where data from next glUniform... call is placed

        size_t _bufferTransferCounterTransferPass {0};
        size_t _bufferTransferCounterRenderPass {0};
        size_t _uniformBufferTransferCounter {0};
        size_t _vertexBufferTransferCounter {0};
        size_t _indexBufferTransferCounter {0};
        size_t _resourceBufferTransferCounter {0};
        size_t _bufferTransferredBytes{0};

        size_t _bufferCreationCounter {0};
        size_t _bufferResizeCounter {0};

        /// Buffer barriers are added during transfer pass, and then waited on before render pass.
        void addBufferBarrier(const VkBufferMemoryBarrier &barrier);

        void addGlUniform(size_t size, const void *data, size_t commandIndex);

        FrameData(VKBackend *backend);
        FrameData() = delete;
        ~FrameData();
        // Executed after the frame was rendered so that it can be reused
        void cleanup();
    private:
        // Creates descriptor pool for current frame
        void createDescriptorPool();
        VKBackend *_backend;
    };

private:
    void draw(VkPrimitiveTopology mode, uint32 numVertices, uint32 startVertex);
    void renderPassTransfer(const Batch& batch);
    void renderPassDraw(const Batch& batch);
    void transferGlUniforms();
    void updateInput();
    void updateTransform(const Batch& batch);
    void updatePipeline();

    vk::VKFramebuffer* syncGPUObject(const Framebuffer *framebuffer);
    VKBuffer* syncGPUObject(const Buffer *buffer);
    VKBuffer* syncGPUObjectNoTransfer(const Buffer *buffer);
    VKTexture* syncGPUObject(const std::shared_ptr<Texture> &texture);
    VKQuery* syncGPUObject(const Query *query);

    void blitToFramebuffer(VKAttachmentTexture &input, const Vec4i& srcViewport, VKAttachmentTexture &output, const Vec4i& dstViewport);

public:
    VKBackend();
    ~VKBackend();
    void shutdown() override;
    vks::Context& getContext() { return _context; }
    void syncProgram(const gpu::ShaderPointer& program) override {}
    void syncCache() override {}
    virtual shader::Dialect getShaderDialect() const { return shader::Dialect::glsl450; }
    // VKTODO: since Vulkan backed does per-frame cleanup too, it's worth investigating if this can be used for it.
    void recycle() const override {}
    void updatePresentFrame(const Mat4& correction = Mat4(), bool primary = true) override;
    void executeFrame(const FramePointer& frame) final;
    void render(const Batch& batch) final;
    bool isTextureManagementSparseEnabled() const override;
    bool supportedTextureFormat(const gpu::Element& format) const override;
    const std::string& getVersion() const override;
    void downloadFramebuffer(const FramebufferPointer& srcFramebuffer, const Vec4i& region, QImage& destImage) final;
    void setDrawCommandBuffer(VkCommandBuffer commandBuffer);
    size_t getNumInputBuffers() const { return _input._invalidBuffers.size(); }
    VkDescriptorImageInfo getDefaultTextureDescriptorInfo();
    // Used by GPU frame player to move camera around
    void enableContextViewCorrectionForFramePlayer() { _transform._viewCorrectionEnabledForFramePlayer = true; };
    void setIsFramePlayer(bool isFramePlayer) { _isFramePlayer = isFramePlayer; };

    static gpu::Primitive getPrimitiveTopologyFromCommand(Batch::Command command, const Batch& batch, size_t paramOffset);

    int getRealUniformLocation(int location);

    static size_t getTotalMemory() { return 8000000; }// VKTODO: return _totalMemory; }
    static size_t getDedicatedMemory() { return 8000000; }// VKTODO: return _dedicatedMemory; }
    static size_t getAvailableMemory() { return 5000000; }
    static bool availableMemoryKnown() { return true; }


    virtual void store_glUniform1i(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniform1f(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniform2f(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniform3f(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniform4f(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniform3fv(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniform4fv(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniform4iv(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniformMatrix3fv(const Batch& batch, size_t paramOffset) final;
    virtual void store_glUniformMatrix4fv(const Batch& batch, size_t paramOffset) final;

    // Draw Stage
    virtual void do_draw(const Batch& batch, size_t paramOffset) final;
    virtual void do_drawIndexed(const Batch& batch, size_t paramOffset) final;
    virtual void do_drawInstanced(const Batch& batch, size_t paramOffset) final;
    virtual void do_drawIndexedInstanced(const Batch& batch, size_t paramOffset) final;
    virtual void do_multiDrawIndirect(const Batch& batch, size_t paramOffset) final;
    virtual void do_multiDrawIndexedIndirect(const Batch& batch, size_t paramOffset) final;

    // Input Stage
    virtual void do_setInputFormat(const Batch& batch, size_t paramOffset) final;
    virtual void do_setInputBuffer(const Batch& batch, size_t paramOffset) final;
    virtual void do_setIndexBuffer(const Batch& batch, size_t paramOffset) final;
    virtual void do_setIndirectBuffer(const Batch& batch, size_t paramOffset) final;
    virtual void do_generateTextureMips(const Batch& batch, size_t paramOffset) final;
    virtual void do_generateTextureMipsWithPipeline(const Batch& batch, size_t paramOffset) final;

    virtual void do_glUniform1i(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniform1f(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniform2f(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniform3f(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniform4f(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniform3fv(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniform4fv(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniform4iv(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniformMatrix3fv(const Batch& batch, size_t paramOffset) final;
    virtual void do_glUniformMatrix4fv(const Batch& batch, size_t paramOffset) final;

    // Transform Stage
    virtual void do_setModelTransform(const Batch& batch, size_t paramOffset) final;
    virtual void do_setViewTransform(const Batch& batch, size_t paramOffset) final;
    virtual void do_setProjectionTransform(const Batch& batch, size_t paramOffset) final;
    virtual void do_setProjectionJitterEnabled(const Batch& batch, size_t paramOffset) final;
    virtual void do_setProjectionJitterSequence(const Batch& batch, size_t paramOffset) final;
    virtual void do_setProjectionJitterScale(const Batch& batch, size_t paramOffset) final;

    virtual void do_setViewportTransform(const Batch& batch, size_t paramOffset) final;
    virtual void do_setDepthRangeTransform(const Batch& batch, size_t paramOffset) final;
    virtual void do_saveViewProjectionTransform(const Batch& batch, size_t paramOffset) final;
    virtual void do_setSavedViewProjectionTransform(const Batch& batch, size_t paramOffset) final;
    virtual void do_copySavedViewProjectionTransformToBuffer(const Batch& batch, size_t paramOffset) final;

    // Uniform Stage
    virtual void do_setUniformBuffer(const Batch& batch, size_t paramOffset) final;

    // Resource Stage
    virtual void do_setResourceBuffer(const Batch& batch, size_t paramOffset) final;
    virtual void do_setResourceTexture(const Batch& batch, size_t paramOffset) final;
    virtual void do_setResourceTextureTable(const Batch& batch, size_t paramOffset) final;
    virtual void do_setResourceFramebufferSwapChainTexture(const Batch& batch, size_t paramOffset) final;

    // Pipeline Stage
    virtual void do_setPipeline(const Batch& batch, size_t paramOffset) final;

    // Output stage
    virtual void do_setFramebuffer(const Batch& batch, size_t paramOffset) final;
    virtual void do_setFramebufferSwapChain(const Batch& batch, size_t paramOffset) final;
    virtual void do_clearFramebuffer(const Batch& batch, size_t paramOffset) final;
    virtual void do_blit(const Batch& batch, size_t paramOffset) final;
    virtual void do_advance(const Batch& batch, size_t paramOffset) final;
    virtual void do_setStateBlendFactor(const Batch& batch, size_t paramOffset) final;
    virtual void do_setStateScissorRect(const Batch& batch, size_t paramOffset) final;

    // Query section
    virtual void do_beginQuery(const Batch& batch, size_t paramOffset) final;
    virtual void do_endQuery(const Batch& batch, size_t paramOffset) final;
    virtual void do_getQuery(const Batch& batch, size_t paramOffset) final;

    // Reset stages
    virtual void do_resetStages(const Batch& batch, size_t paramOffset) final;

    virtual void do_disableContextViewCorrection(const Batch& batch, size_t paramOffset) final;
    virtual void do_restoreContextViewCorrection(const Batch& batch, size_t paramOffset) final;
    virtual void do_setContextMirrorViewCorrection(const Batch& batch, size_t paramOffset) final;

    virtual void do_disableContextStereo(const Batch& batch, size_t paramOffset) final;
    virtual void do_restoreContextStereo(const Batch& batch, size_t paramOffset) final;

    // Other
    virtual void do_runLambda(const Batch& batch, size_t paramOffset) final;
    virtual void do_startNamedCall(const Batch& batch, size_t paramOffset) final;
    virtual void do_stopNamedCall(const Batch& batch, size_t paramOffset) final;

    // Performance profiling markers
    virtual void do_pushProfileRange(const Batch& batch, size_t paramOffset) final;
    virtual void do_popProfileRange(const Batch& batch, size_t paramOffset) final;

protected:
    // Initializes parts of the backend that can't be initialized in the constuctor.
    void initBeforeFirstFrame();

    void initTransform();
    void initDefaultTexture();

    // Gets a frame data object from the pool and sets _currentFrame to point to it.
    // Needs to be called before frame command buffers creation starts
    void acquireFrameData();
    // Called after frame command buffers are generated.
    // Pointer needs to be kept until rendering finished.
    void releaseFrameData() { _currentFrame.reset(); };
public:
    // Called after frame finishes rendering. Cleans up and puts frame data object back to the pool.
    void recyclePreviousFrame();
    void waitForGPU();

    void releaseExternalTexture(GLuint id, const Texture::ExternalRecycler& recycler);

    // VKTODO: quick hack
    VKFramebuffer *_outputTexture{ nullptr };
protected:
    struct TextureManagementStageState {
        bool _sparseCapable{ false };
        std::shared_ptr<VKTextureTransferEngine> _transferEngine;
    } _textureManagement;

    virtual void initTextureManagementStage();
    virtual void killTextureManagementStage();

    void transitionInputImageLayouts(); // This can be called only form `updateRenderPass`
    void transitionAttachmentImageLayouts(gpu::Framebuffer &framebuffer); // This can be called only form `updateRenderPass`

    // These are filled by syncGPUObject() calls, and are needed to track backend objects so that they can be destroyed before
    // destroying backend.
    // Access to these objects happens only from the backend thread. Destructors don't access them directly, but through a recycler.
    std::unordered_set<VKFramebuffer*> _framebuffers;
    std::unordered_set<VKBuffer*> _buffers;
    std::unordered_set<VKTexture*> _textures;
    std::unordered_set<VKQuery*> _queries;
    void perFrameCleanup();
    // Called by the destructor
    void beforeShutdownCleanup();
    void dumpVmaMemoryStats();

    // Temporary vectors for updating descriptor sets. Created here once, since allocation is expensive.
    std::vector<VkWriteDescriptorSet> uniformVkWriteDescriptorSets;
    std::vector<VkDescriptorBufferInfo> uniformVkDescriptorBufferInfo;
    std::vector<VkWriteDescriptorSet> textureVkWriteDescriptorSets;
    std::vector<VkDescriptorImageInfo> textureVkDescriptorBufferInfo;
    std::vector<VkWriteDescriptorSet> storageVkWriteDescriptorSets;
    std::vector<VkDescriptorBufferInfo> storageVkDescriptorBufferInfo;

    std::mutex _externalTexturesMutex;
    std::list<std::pair<GLuint, Texture::ExternalRecycler>> _externalTexturesTrash;

    // Logical device, application's view of the physical device (GPU)
    // VkPipeline cache object
    VkPipelineCache _pipelineCache;

    vks::Context& _context{ vks::Context::get() };
    std::shared_ptr<gpu::Texture> _defaultTexture;
    VKTexture* _defaultTextureVk{ nullptr };
    VkDescriptorImageInfo _defaultTextureImageInfo{};
    std::shared_ptr<gpu::Texture> _defaultSkyboxTexture;
    VKTexture* _defaultSkyboxTextureVk{ nullptr };
    VkDescriptorImageInfo _defaultSkyboxTextureImageInfo{};
    friend class VKBuffer;
    friend class VKFramebuffer;
    friend class VKQuery;
    VkCommandBuffer _currentCommandBuffer;
    size_t _commandIndex{ 0 };
    int _currentDraw{ -1 };
    bool _inRenderTransferPass{ false };
    // VKTODO: maybe move to _transform?
    Vec4i _currentScissorRect{ 0 };
    // This allows for one frame to be renderer while commands are generated for next one already
    std::vector<std::shared_ptr<FrameData>> _framePool;
    std::deque<std::shared_ptr<FrameData>> _framesToReuse;
    // Frame for which commands are currently generated
    std::shared_ptr<FrameData> _currentFrame;
    // Frame for which command buffer is already generated and it's currently being rendered.
    std::shared_ptr<FrameData> _currentlyRenderedFrame;
    // Frame that was previously rendered. Can be recycled after waiting for _vkWindow->_previousFrameFence.
    std::shared_ptr<FrameData> _previouslyRenderedFrame;
    size_t _frameCounter{ 0 };

    // Safety check to ensure that shutdown was completed before destruction.
    std::atomic<bool> isBackendShutdownComplete{ false };

    typedef void (VKBackend::*CommandCall)(const Batch&, size_t);
    static std::array<VKBackend::CommandCall, Batch::NUM_COMMANDS> _commandCalls;
    static const size_t INVALID_OFFSET = (size_t)-1;
    static size_t UNIFORM_BUFFER_OFFSET_ALIGNMENT;
    bool _isFramePlayer {false};
    bool _isInitialized {false};
};

}}  // namespace gpu::vulkan

#endif
