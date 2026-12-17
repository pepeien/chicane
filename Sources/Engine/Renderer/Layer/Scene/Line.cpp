#include "Chicane/Renderer/Layer/Scene/Line.hpp"

#include <array>
#include <cstring>

#include "Chicane/Core/Tracer.hpp"
#include "Chicane/Renderer/Backend.hpp"
#include "Chicane/Renderer/Debug.hpp"
#include "Chicane/Renderer/Draw/Poly.hpp"
#include "Chicane/Renderer/Draw/Poly/Topology.hpp"
#include "Chicane/Renderer/Feature.hpp"
#include "Chicane/Renderer/Layer/Scene.hpp"
#include "Chicane/Renderer/Layer/Util.hpp"
#include "Chicane/Renderer/RHI/Line/Push.hpp"
#include "Chicane/Renderer/RHI/Outline/Push.hpp"
#include "Chicane/Renderer/Shader/Bindings.hpp"

namespace Chicane
{
    namespace Renderer
    {
        LSceneLine::LSceneLine()
            : LSceneLine(SCENE_LINE_LAYER_ID)
        {}

        LSceneLine::LSceneLine(const String& inId)
            : Layer(inId)
        {}

        void LSceneLine::onInit()
        {
            RHI::Device* device = m_backend->getRHIDevice();

            RHI::BindGroupLayoutCreateInfo layout;
            RHI::Binding                   binding;
            binding.binding     = RHI_BINDING_CAMERA;
            binding.type        = RHI::BindingType::UniformBuffer;
            binding.bIsVertex   = true;
            binding.bIsFragment = false;
            layout.bindings.push_back(binding);
            binding.binding     = RHI_BINDING_MESH_INSTANCES;
            binding.type        = RHI::BindingType::StorageBuffer;
            binding.bIsVertex   = true;
            binding.bIsFragment = false;
            layout.bindings.push_back(binding);
            m_layout = device->createBindGroupLayout(layout);

            auto makeMesh = [&](RHI::FillMode                            inFill,
                                RHI::PrimitiveTopology                   inTopology,
                                bool                                     bInHasDepth,
                                RHI::StencilMode                         inStencil,
                                bool                                     bInHasColorWrite,
                                std::uint32_t                            inPush,
                                const String&                            inVertex,
                                const String&                            inFragment,
                                const std::vector<RHI::VertexAttribute>& inAttributes)
            {
                RHI::PipelineCreateInfo desc;
                desc.vertexPath       = inVertex;
                desc.fragmentPath     = inFragment;
                desc.vertexStride     = sizeof(Vertex);
                desc.vertexAttributes = inAttributes;
                desc.topology         = inTopology;
                desc.fill             = inFill;
                desc.cull             = CullingMode::None;
                desc.bHasDepthTest    = bInHasDepth;
                desc.bHasDepthWrite   = false;
                desc.depthCompare     = DepthCompare::LessOrEqual;
                desc.stencil          = inStencil;
                desc.blend            = RHI::BlendMode::None;
                desc.bHasColorWrite   = bInHasColorWrite;
                desc.bHasColor        = true;
                desc.bHasDepth        = true;
                desc.colorFormat      = device->sceneColorFormat();
                desc.depthFormat      = device->sceneDepthFormat();
                desc.pushConstantSize = inPush;
                desc.bHasPushVertex   = inPush > 0;
                desc.bHasPushFragment = inPush > 0;
                desc.layouts          = {m_layout};
                return device->createPipeline(desc);
            };

            m_meshPipeline           = makeMesh(RHI::FillMode::Line,
                                                RHI::PrimitiveTopology::TriangleList,
                                                true,
                                                RHI::StencilMode::None,
                                                true,
                                                sizeof(RHI::LinePush),
                                                "Assets/Engine/Shaders/Scene/Line",
                                                "Assets/Engine/Shaders/Scene/Line",
                                                rhiPoly3DColorAttributes());
            m_linePipeline           = makeMesh(RHI::FillMode::Fill,
                                                RHI::PrimitiveTopology::LineList,
                                                true,
                                                RHI::StencilMode::None,
                                                true,
                                                sizeof(RHI::LinePush),
                                                "Assets/Engine/Shaders/Scene/Line",
                                                "Assets/Engine/Shaders/Scene/Line",
                                                rhiPoly3DColorAttributes());
            m_lineForegroundPipeline = makeMesh(RHI::FillMode::Fill,
                                                RHI::PrimitiveTopology::LineList,
                                                false,
                                                RHI::StencilMode::None,
                                                true,
                                                sizeof(RHI::LinePush),
                                                "Assets/Engine/Shaders/Scene/Line",
                                                "Assets/Engine/Shaders/Scene/Line",
                                                rhiPoly3DColorAttributes());
            m_outlineMaskPipeline    = makeMesh(RHI::FillMode::Fill,
                                                RHI::PrimitiveTopology::TriangleList,
                                                true,
                                                RHI::StencilMode::WriteReplace,
                                                false,
                                                sizeof(RHI::OutlinePush),
                                                "Assets/Engine/Shaders/Scene/Outline",
                                                "Assets/Engine/Shaders/Scene/Outline",
                                                rhiPoly3DPositionAttributes());
            m_outlinePipeline        = makeMesh(RHI::FillMode::Fill,
                                                RHI::PrimitiveTopology::TriangleList,
                                                true,
                                                RHI::StencilMode::TestNotEqual,
                                                true,
                                                sizeof(RHI::OutlinePush),
                                                "Assets/Engine/Shaders/Scene/Outline",
                                                "Assets/Engine/Shaders/Scene/Outline",
                                                rhiPoly3DPositionAttributes());
        }

        void LSceneLine::onDestruction()
        {
            RHI::Device* device = m_backend->getRHIDevice();
            if (!device)
            {
                return;
            }

            for (LSceneLineGeometry& slot : m_immediate)
            {
                if (slot.vertex.handle)
                {
                    device->destroyBuffer(slot.vertex);
                }

                if (slot.index.handle)
                {
                    device->destroyBuffer(slot.index);
                }
            }
            m_immediate.clear();
            for (RHI::BindGroup group : m_groups)
            {
                device->destroyBindGroup(group);
            }
            device->destroyPipeline(m_meshPipeline);
            device->destroyPipeline(m_linePipeline);
            device->destroyPipeline(m_lineForegroundPipeline);
            device->destroyPipeline(m_outlineMaskPipeline);
            device->destroyPipeline(m_outlinePipeline);
            device->destroyBindGroupLayout(m_layout);
        }

        bool LSceneLine::shouldDrawMeshWireframe(const Frame& inFrame) const
        {
            if (inFrame.hasDraws(DrawPolyType::e3D, DrawPolyMode::Fill) &&
                inFrame.hasFeature(RendererFeature::Wireframe))
            {
                return true;
            }

            for (const DrawPoly& draw : inFrame.getDraws(DrawPolyType::e3D, DrawPolyMode::Line))
            {
                if (!draw.isLineList())
                {
                    return true;
                }
            }

            return false;
        }

        bool LSceneLine::shouldDrawLineList(const Frame& inFrame) const
        {
            for (const DrawPoly& draw : inFrame.getDraws(DrawPolyType::e3D, DrawPolyMode::Line))
            {
                if (draw.isLineList())
                {
                    return true;
                }
            }

            return false;
        }

        bool LSceneLine::shouldDrawOutline(const Frame& inFrame) const
        {
            return inFrame.hasFeature(RendererFeature::Outline) && inFrame.hasOutlineDraws();
        }

        Vec4 LSceneLine::getWireframeColor() const
        {
            return Debug::MESH_COLOR;
        }

        Vec4 LSceneLine::getOutlineColor() const
        {
            return Vec4(static_cast<float>(OUTLINE_COLOR.r) / 255.0f,
                        static_cast<float>(OUTLINE_COLOR.g) / 255.0f,
                        static_cast<float>(OUTLINE_COLOR.b) / 255.0f,
                        static_cast<float>(OUTLINE_COLOR.a) / 255.0f);
        }

        bool LSceneLine::onBeginRender(const Frame& inFrame)
        {
            return shouldDrawMeshWireframe(inFrame) || shouldDrawLineList(inFrame) || shouldDrawOutline(inFrame);
        }

        LSceneLineGeometry& LSceneLine::ensureImmediate(RHI::Device*  inDevice,
                                                        const Frame&  inFrame,
                                                        std::uint32_t inFrameIndex)
        {
            if (m_immediate.size() <= inFrameIndex)
            {
                m_immediate.resize(inFrameIndex + 1);
            }

            LSceneLineGeometry& slot        = m_immediate[inFrameIndex];
            const std::size_t   vertexBytes = sizeof(Vertex) * inFrame.getImmediateVertices().size();
            const std::size_t   indexBytes  = sizeof(Vertex::Index) * inFrame.getImmediateIndices().size();

            if (vertexBytes > slot.vertexBytes)
            {
                if (slot.vertex.handle)
                {
                    inDevice->destroyBuffer(slot.vertex);
                }
                RHI::BufferCreateInfo desc;
                desc.size           = vertexBytes;
                desc.usage          = RHI::BufferUsage::Vertex;
                desc.bHasHostAccess = true;
                slot.vertex         = inDevice->createBuffer(desc);
                slot.vertexBytes    = vertexBytes;
            }

            if (indexBytes > slot.indexBytes)
            {
                if (slot.index.handle)
                {
                    inDevice->destroyBuffer(slot.index);
                }
                RHI::BufferCreateInfo desc;
                desc.size           = indexBytes;
                desc.usage          = RHI::BufferUsage::Index;
                desc.bHasHostAccess = true;
                slot.index          = inDevice->createBuffer(desc);
                slot.indexBytes     = indexBytes;
            }

            if (vertexBytes > 0)
            {
                inDevice->updateBuffer(slot.vertex, inFrame.getImmediateVertices().data(), vertexBytes);
            }

            if (indexBytes > 0)
            {
                inDevice->updateBuffer(slot.index, inFrame.getImmediateIndices().data(), indexBytes);
            }

            return slot;
        }

        void LSceneLine::drawOutline(RHI::CommandList* inCommands,
                                     const Frame&      inFrame,
                                     float             inOffsetX,
                                     float             inOffsetY)
        {
            const Vec4       outlineColor = getOutlineColor();
            RHI::OutlinePush push;
            push.pixelOffset[0] = inOffsetX;
            push.pixelOffset[1] = inOffsetY;
            push.color[0]       = outlineColor.x;
            push.color[1]       = outlineColor.y;
            push.color[2]       = outlineColor.z;
            push.color[3]       = outlineColor.w;
            inCommands->pushConstants(&push, sizeof(push));

            for (const DrawPoly& draw : inFrame.getOutlineDraws())
            {
                inCommands->drawIndexed(draw.indexCount,
                                        draw.instanceCount,
                                        draw.indexStart,
                                        draw.vertexStart,
                                        draw.instanceStart);
            }
        }

        void LSceneLine::onRender(const Frame& inFrame, void* inData)
        {
            CH_TRACER_SCOPE_NAMED("Debug Lines");

            RHI::Frame*  rhi    = static_cast<RHI::Frame*>(inData);
            LScene*      parent = m_backend->getLayer<LScene>(SCENE_LAYER_ID);
            RHI::Device* device = m_backend->getRHIDevice();
            if (!parent)
            {
                return;
            }

            rhiReplaceGroup(
                device,
                m_groups,
                rhi->frameIndex,
                m_layout,
                {
                    {RHI_BINDING_CAMERA,         RHI::BindingType::UniformBuffer, rhi->cameraBuffer,     {}, {}, 0},
                    {RHI_BINDING_MESH_INSTANCES, RHI::BindingType::StorageBuffer, rhi->instance3DBuffer, {}, {}, 0}
            });

            rhi->commands->beginPass(rhiScenePass(*rhi, true, RHI::LoadOp::Load, RHI::LoadOp::Load));
            rhiApplyView(rhi->commands, m_backend, this);

            if (shouldDrawMeshWireframe(inFrame))
            {
                rhi->commands->bindPipeline(m_meshPipeline);
                rhi->commands->bindGroup(0, m_groups[rhi->frameIndex]);
                rhi->commands->bindVertexBuffer(parent->modelVertexBuffer);
                rhi->commands->bindIndexBuffer(parent->modelIndexBuffer);

                const Vec4    wireframeColor = getWireframeColor();
                RHI::LinePush push;
                push.color[0] = wireframeColor.x;
                push.color[1] = wireframeColor.y;
                push.color[2] = wireframeColor.z;
                push.color[3] = wireframeColor.w;
                push.extra[0] = 1.0f;
                rhi->commands->pushConstants(&push, sizeof(push));

                auto drawBatch = [&](DrawPolyMode inMode)
                {
                    for (const DrawPoly& draw : inFrame.getDraws(DrawPolyType::e3D, inMode))
                    {
                        if (draw.isLineList())
                        {
                            continue;
                        }

                        rhi->commands->drawIndexed(draw.indexCount,
                                                   draw.instanceCount,
                                                   draw.indexStart,
                                                   draw.vertexStart,
                                                   draw.instanceStart);
                    }
                };

                if (inFrame.hasDraws(DrawPolyType::e3D, DrawPolyMode::Line))
                {
                    drawBatch(DrawPolyMode::Line);
                }

                if (inFrame.hasFeature(RendererFeature::Wireframe))
                {
                    auto drawWireframe = [&](const DrawPoly::List& inDraws)
                    {
                        for (const DrawPoly& draw : inDraws)
                        {
                            rhi->commands->drawIndexed(draw.indexCount,
                                                       draw.instanceCount,
                                                       draw.indexStart,
                                                       draw.vertexStart,
                                                       draw.instanceStart);
                        }
                    };

                    drawWireframe(inFrame.getSceneDraws());
                    drawWireframe(inFrame.getIgnoreDepthDraws());
                }
            }

            if (shouldDrawOutline(inFrame))
            {
                rhi->commands->bindPipeline(m_outlineMaskPipeline);
                rhi->commands->bindGroup(0, m_groups[rhi->frameIndex]);
                rhi->commands->bindVertexBuffer(parent->modelVertexBuffer);
                rhi->commands->bindIndexBuffer(parent->modelIndexBuffer);
                drawOutline(rhi->commands, inFrame, 0.0f, 0.0f);

                rhi->commands->bindPipeline(m_outlinePipeline);
                rhi->commands->bindGroup(0, m_groups[rhi->frameIndex]);
                rhi->commands->bindVertexBuffer(parent->modelVertexBuffer);
                rhi->commands->bindIndexBuffer(parent->modelIndexBuffer);

                const RHI::Viewport viewport = m_backend->getRHIViewport(this);
                const float         scaleX   = viewport.size.x > 0.0f ? 4.0f / viewport.size.x : 0.0f;
                const float         scaleY   = viewport.size.y > 0.0f ? 4.0f / viewport.size.y : 0.0f;
                static const std::array<std::array<float, 2>, 8> offsets = {
                    {{1.0f, 0.0f},
                     {-1.0f, 0.0f},
                     {0.0f, 1.0f},
                     {0.0f, -1.0f},
                     {0.70710678f, 0.70710678f},
                     {0.70710678f, -0.70710678f},
                     {-0.70710678f, 0.70710678f},
                     {-0.70710678f, -0.70710678f}}
                };
                for (const std::array<float, 2>& offset : offsets)
                {
                    drawOutline(rhi->commands, inFrame, offset[0] * scaleX, offset[1] * scaleY);
                }
            }

            if (shouldDrawLineList(inFrame) && inFrame.hasImmediateVertices())
            {
                LSceneLineGeometry& immediate = ensureImmediate(device, inFrame, rhi->frameIndex);
                for (const DrawPoly& draw : inFrame.getDraws(DrawPolyType::e3D, DrawPolyMode::Line))
                {
                    if (!draw.isLineList())
                    {
                        continue;
                    }

                    rhi->commands->bindPipeline(inFrame.isForegroundDraw(draw) ? m_lineForegroundPipeline
                                                                               : m_linePipeline);
                    rhi->commands->bindGroup(0, m_groups[rhi->frameIndex]);
                    rhi->commands->bindVertexBuffer(immediate.vertex);
                    rhi->commands->setLineWidth(1.0f);
                    RHI::LinePush push;
                    push.extra[0] = 0.0f;
                    rhi->commands->pushConstants(&push, sizeof(push));
                    const bool bIndexCountZero = static_cast<bool>(draw.indexCount == 0);

                    if (bIndexCountZero)
                    {
                        rhi->commands->draw(draw.vertexCount, draw.instanceCount, draw.vertexStart, draw.instanceStart);
                    }

                    if (!bIndexCountZero)
                    {
                        rhi->commands->bindIndexBuffer(immediate.index);
                        rhi->commands->drawIndexed(draw.indexCount,
                                                   draw.instanceCount,
                                                   draw.indexStart,
                                                   draw.vertexStart,
                                                   draw.instanceStart);
                    }
                }
            }

            rhi->commands->endPass();
        }
    }
}
