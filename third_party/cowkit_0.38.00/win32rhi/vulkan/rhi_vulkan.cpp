// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
// Vulkan 1.0 + KHR_surface + KHR_win32_surface + KHR_swapchain.
// [patched] CowKit 0.37.46, requested by Forrest Cowcat ("想走win32rhi那套 然后跑在Linux上"): Linux too, KHR_xcb_surface.
// Serialized UI thread. No GPU work reads a staging allocation after present returns.
#include "../backend.h"
#include "../frame.h"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#include <xcb/xcb.h>
#include <cstdlib>
#endif
#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#ifndef _WIN32
#include "headers/vulkan_core.h"
#include "headers/vulkan_xcb.h"
#elif defined(COWKIT_USE_VULKAN_SDK)
#include <vulkan/vulkan_core.h>
#include <vulkan/vulkan_win32.h>
#else
#include "headers/vulkan_core.h"
#include "headers/vulkan_win32.h"
#endif
#include <algorithm>
#include <cstring>
#include <cstdio>
#include <memory>
#include <vector>

namespace win32rhi::vulkan {
namespace {
#ifdef _WIN32
using Target = HWND;
#define PLATFORM_COMMANDS(X) X(GetPhysicalDeviceWin32PresentationSupportKHR) X(CreateWin32SurfaceKHR)
bool alive(HWND h) { return IsWindow(h); }
bool clientSize(HWND h, int& w, int& t) {
    RECT area{};
    if (!GetClientRect(h, &area)) return false;
    w = area.right; t = area.bottom;
    return true;
}
#else
using Target = NativeXcb;
#define PLATFORM_COMMANDS(X) X(CreateXcbSurfaceKHR)
bool clientSize(const NativeXcb& t, int& w, int& h) {
    if (!t.connection || !t.window) return false;
    auto c = static_cast<xcb_connection_t*>(t.connection);
    auto g = xcb_get_geometry_reply(c, xcb_get_geometry(c, t.window), nullptr);
    if (!g) return false;
    w = g->width; h = g->height;
    std::free(g);
    return true;
}
bool alive(const NativeXcb& t) { int w, h; return clientSize(t, w, h); }
#endif
#define COMMANDS(X) PLATFORM_COMMANDS(X) \
 X(DestroyInstance) X(EnumeratePhysicalDevices) X(GetPhysicalDeviceProperties) \
 X(GetPhysicalDeviceFormatProperties) X(GetPhysicalDeviceMemoryProperties) \
 X(GetPhysicalDeviceQueueFamilyProperties) X(DestroySurfaceKHR) X(GetPhysicalDeviceSurfaceSupportKHR) \
 X(GetPhysicalDeviceSurfaceFormatsKHR) X(GetPhysicalDeviceSurfaceCapabilitiesKHR) \
 X(CreateDevice) X(DestroyDevice) X(GetDeviceQueue) X(GetDeviceProcAddr)
#define DEVICE_COMMANDS(X) \
 X(CreateSwapchainKHR) X(DestroySwapchainKHR) X(GetSwapchainImagesKHR) X(AcquireNextImageKHR) \
 X(QueuePresentKHR) X(QueueSubmit) X(QueueWaitIdle) X(DeviceWaitIdle) \
 X(CreateCommandPool) X(DestroyCommandPool) X(AllocateCommandBuffers) X(ResetCommandPool) \
 X(BeginCommandBuffer) X(EndCommandBuffer) X(CmdPipelineBarrier) X(CmdCopyBufferToImage) \
 X(CmdBlitImage) X(CmdClearColorImage) X(CmdCopyImage) X(CreateImage) X(DestroyImage) \
 X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(GetImageMemoryRequirements) \
 X(AllocateMemory) X(FreeMemory) X(BindBufferMemory) X(BindImageMemory) X(MapMemory) X(UnmapMemory) \
 X(CreateFence) X(DestroyFence) X(ResetFences) X(WaitForFences)
struct Functions {
#define DECL(n) PFN_vk##n n{};
    COMMANDS(DECL)
    DEVICE_COMMANDS(DECL)
#undef DECL
} vk;
#ifdef _WIN32
HMODULE dll{};
#else
void* dll{};
#endif
VkInstance instance{};
VkDevice dev{};
VkPhysicalDevice gpu{};
VkQueue queue{};
uint32_t family{};
VkPhysicalDeviceMemoryProperties mem{};
std::string description;
template<class T, class U> T pointer(U p) {
    T out{};
    static_assert(sizeof(out) == sizeof(p));
    std::memcpy(&out, &p, sizeof(out));
    return out;
}
template<class T> T init(VkStructureType type) { T x{}; x.sType = type; return x; }
struct Failure { VkResult code; const char* where; };
void check(VkResult r, const char* where) {
    if (r != VK_SUCCESS) throw Failure{r,where};
}
#define VK(call) check(vk.call, #call)
std::string explain(Failure f) {
    return std::string(f.where) + " VkResult=" + std::to_string(f.code);
}
bool boot(bool software, std::string& why) {
#ifdef _WIN32
    wchar_t path[MAX_PATH]{};
    constexpr wchar_t suffix[] = L"\\vulkan-1.dll";
    const UINT size = GetSystemDirectoryW(path, MAX_PATH);
    if (!size || size > MAX_PATH - sizeof(suffix)/sizeof(wchar_t)) {
        why = "cannot locate system directory"; return false;
    }
    std::memcpy(path+size, suffix, sizeof(suffix));
    dll = LoadLibraryW(path);
    if (!dll) { why = "system vulkan-1.dll unavailable"; return false; }
    auto get = pointer<PFN_vkGetInstanceProcAddr>(GetProcAddress(dll,"vkGetInstanceProcAddr"));
    const char* ext[] = {VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_WIN32_SURFACE_EXTENSION_NAME};
#else
    dll = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    if (!dll) { why = "libvulkan.so.1 unavailable"; return false; }
    auto get = pointer<PFN_vkGetInstanceProcAddr>(dlsym(dll,"vkGetInstanceProcAddr"));
    const char* ext[] = {VK_KHR_SURFACE_EXTENSION_NAME,VK_KHR_XCB_SURFACE_EXTENSION_NAME};
#endif
    if (!get) { why = "no vkGetInstanceProcAddr"; return false; }
    auto create = pointer<PFN_vkCreateInstance>(get(nullptr,"vkCreateInstance"));
    if (!create) { why = "no vkCreateInstance"; return false; }
    auto ci = init<VkInstanceCreateInfo>(VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO);
    ci.enabledExtensionCount = 2; ci.ppEnabledExtensionNames = ext;
    check(create(&ci,nullptr,&instance),"vkCreateInstance");
#define LOAD(n) if (!(vk.n = pointer<PFN_vk##n>(get(instance,"vk" #n)))) { why = "missing vk" #n; return false; }
    COMMANDS(LOAD)
#undef LOAD
    uint32_t count = 0;
    VK(EnumeratePhysicalDevices(instance,&count,nullptr));
    if (!count) { why = "no Vulkan device"; return false; }
    std::vector<VkPhysicalDevice> devices(count);
    VK(EnumeratePhysicalDevices(instance,&count,devices.data()));
    for (const auto candidate : devices) {
        VkPhysicalDeviceProperties props{};
        vk.GetPhysicalDeviceProperties(candidate,&props);
        if (!software && props.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU) continue;
        VkFormatProperties features{};
        vk.GetPhysicalDeviceFormatProperties(candidate,VK_FORMAT_B8G8R8A8_UNORM,&features);
        if (!(features.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT)) continue;
        uint32_t total = 0;
        vk.GetPhysicalDeviceQueueFamilyProperties(candidate,&total,nullptr);
        std::vector<VkQueueFamilyProperties> families(total);
        vk.GetPhysicalDeviceQueueFamilyProperties(candidate,&total,families.data());
        for (uint32_t i=0; i<total; ++i) {
            if (!(families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
#ifdef _WIN32
            if (!vk.GetPhysicalDeviceWin32PresentationSupportKHR(candidate,i)) continue;
#endif  // xcb: asked per window, in openSurface()
            const float weight = 1.0f;
            auto q = init<VkDeviceQueueCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO);
            q.queueFamilyIndex=i; q.queueCount=1; q.pQueuePriorities=&weight;
            const char* swap = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
            auto dc = init<VkDeviceCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO);
            dc.queueCreateInfoCount=1; dc.pQueueCreateInfos=&q;
            dc.enabledExtensionCount=1; dc.ppEnabledExtensionNames=&swap;
            VkDevice tmp{};
            if (vk.CreateDevice(candidate,&dc,nullptr,&tmp) != VK_SUCCESS) continue;
            gpu=candidate; dev=tmp; family=i;
#define LOAD(n) if (!(vk.n = pointer<PFN_vk##n>(vk.GetDeviceProcAddr(dev,"vk" #n)))) { why = "missing vk" #n; return false; }
            DEVICE_COMMANDS(LOAD)
#undef LOAD
            vk.GetDeviceQueue(dev,i,0,&queue);
            vk.GetPhysicalDeviceMemoryProperties(gpu,&mem);
            description = std::string("Vulkan on ") + props.deviceName + " (device API " +
                std::to_string(VK_VERSION_MAJOR(props.apiVersion)) + "." +
                std::to_string(VK_VERSION_MINOR(props.apiVersion)) + ", header " + std::to_string(VK_HEADER_VERSION) + ", transfer/blit)";
            return true;
        }
    }
    why = "no eligible Vulkan graphics/present queue with KHR_swapchain";
    return false;
}

void allocate(const VkMemoryRequirements& req, VkMemoryPropertyFlags flags, VkDeviceMemory& memory) {
    for (uint32_t i=0; i<mem.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & (1u<<i)) && (mem.memoryTypes[i].propertyFlags & flags)==flags) {
            auto a=init<VkMemoryAllocateInfo>(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);
            a.allocationSize=req.size; a.memoryTypeIndex=i;
            VK(AllocateMemory(dev,&a,nullptr,&memory));
            return;
        }
    }
    throw Failure{VK_ERROR_FEATURE_NOT_PRESENT,"memory type"};
}
constexpr VkImageLayout dst=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, src=VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
constexpr VkImageLayout discard=VK_IMAGE_LAYOUT_UNDEFINED, visible=VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
constexpr VkImageSubresourceLayers layer{VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
constexpr VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
void barrier(VkCommandBuffer cmd,VkImage image,VkImageLayout from,VkImageLayout to) {
    auto b=init<VkImageMemoryBarrier>(VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER);
    b.oldLayout=from; b.newLayout=to; b.image=image; b.subresourceRange=range;
    b.srcQueueFamilyIndex=b.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
    if (from==dst) b.srcAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
    if (from==src) b.srcAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
    if (to==dst) b.dstAccessMask=VK_ACCESS_TRANSFER_WRITE_BIT;
    if (to==src) b.dstAccessMask=VK_ACCESS_TRANSFER_READ_BIT;
    vk.CmdPipelineBarrier(cmd,VK_PIPELINE_STAGE_TRANSFER_BIT,
        to==visible ? VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT : VK_PIPELINE_STAGE_TRANSFER_BIT,
        0,0,nullptr,0,nullptr,1,&b);
}
struct Texture {
    VkImage image{};
    VkDeviceMemory memory{};
    uint32_t w{},h{};
    VkFormat format{};
    void clear() {
        if (image) vk.DestroyImage(dev,image,nullptr);
        if (memory) vk.FreeMemory(dev,memory,nullptr);
        image={}; memory={}; w=h=0;
    }
    ~Texture() { clear(); }
    void make(uint32_t x,uint32_t y,VkFormat f) {
        clear();
        auto ci=init<VkImageCreateInfo>(VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO);
        ci.imageType=VK_IMAGE_TYPE_2D; ci.format=f; ci.extent={x,y,1};
        ci.mipLevels=ci.arrayLayers=1; ci.samples=VK_SAMPLE_COUNT_1_BIT;
        ci.usage=VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        VK(CreateImage(dev,&ci,nullptr,&image));
        VkMemoryRequirements req{};
        vk.GetImageMemoryRequirements(dev,image,&req);
        allocate(req,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,memory);
        VK(BindImageMemory(dev,image,memory,0));
        w=x; h=y; format=f;
    }
};

class View final : public Presenter {
    Target window;
    VkSurfaceKHR surface{};
    VkSwapchainKHR chain{};
    VkFormat format{};
    VkExtent2D extent{};
    std::vector<VkImage> images;
    VkCommandPool pool{};
    VkCommandBuffer cmd{};
    VkFence acquired{};
    VkBuffer buffer{};
    VkDeviceMemory host{};
    void* mapped{};
    Texture picture, scaled;
    bool refresh=true;
    void freeBuffer() {
        if (mapped) vk.UnmapMemory(dev,host);
        if (buffer) vk.DestroyBuffer(dev,buffer,nullptr);
        if (host) vk.FreeMemory(dev,host,nullptr);
        mapped=nullptr; buffer={}; host={};
    }
    void retire() {
        if (chain) {
            vk.DeviceWaitIdle(dev);
            vk.DestroySwapchainKHR(dev,chain,nullptr);
            chain={};
        }
        refresh=true;
    }
    void resize(uint32_t w,uint32_t h) {
        retire();
        VkSurfaceCapabilitiesKHR caps{};
        VK(GetPhysicalDeviceSurfaceCapabilitiesKHR(gpu,surface,&caps));
        if (!(caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) ||
            !(caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR))
            throw Failure{VK_ERROR_FORMAT_NOT_SUPPORTED,"opaque transfer destination"};
        extent=caps.currentExtent;
        if (extent.width==UINT32_MAX) {
            extent.width=std::clamp(w,caps.minImageExtent.width,caps.maxImageExtent.width);
            extent.height=std::clamp(h,caps.minImageExtent.height,caps.maxImageExtent.height);
        }
        if (!extent.width || !extent.height) return;
        uint32_t count=0;
        VK(GetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&count,nullptr));
        std::vector<VkSurfaceFormatKHR> formats(count);
        VK(GetPhysicalDeviceSurfaceFormatsKHR(gpu,surface,&count,formats.data()));
        format=VK_FORMAT_UNDEFINED;
        for (auto f : formats) {
            if (f.colorSpace!=VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) continue;
            if (f.format==VK_FORMAT_UNDEFINED) f.format=VK_FORMAT_B8G8R8A8_UNORM;
            if (f.format!=VK_FORMAT_B8G8R8A8_UNORM && f.format!=VK_FORMAT_R8G8B8A8_UNORM) continue;
            VkFormatProperties props{};
            vk.GetPhysicalDeviceFormatProperties(gpu,f.format,&props);
            if (props.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT) {
                format=f.format; break;
            }
        }
        if (format==VK_FORMAT_UNDEFINED) throw Failure{VK_ERROR_FORMAT_NOT_SUPPORTED,"UNORM blit surface"};
        auto ci=init<VkSwapchainCreateInfoKHR>(VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR);
        ci.surface=surface;
        ci.minImageCount=caps.minImageCount;
        if (!caps.maxImageCount || ci.minImageCount<caps.maxImageCount) ++ci.minImageCount;
        ci.imageFormat=format; ci.imageColorSpace=VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        ci.imageExtent=extent; ci.imageArrayLayers=1; ci.imageUsage=VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ci.preTransform=caps.currentTransform; ci.compositeAlpha=VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        ci.presentMode=VK_PRESENT_MODE_FIFO_KHR; ci.clipped=VK_TRUE;
        VK(CreateSwapchainKHR(dev,&ci,nullptr,&chain));
        VK(GetSwapchainImagesKHR(dev,chain,&count,nullptr));
        images.resize(count);
        VK(GetSwapchainImagesKHR(dev,chain,&count,images.data()));
    }
    void storage(uint32_t w,uint32_t h) {
        if (mapped && w==picture.w && h==picture.h) return;
        refresh=true;
        freeBuffer();
        picture.make(w,h,VK_FORMAT_B8G8R8A8_UNORM);
        auto b=init<VkBufferCreateInfo>(VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
        b.size=VkDeviceSize(w)*h*4;
        b.usage=VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        VK(CreateBuffer(dev,&b,nullptr,&buffer));
        VkMemoryRequirements req{};
        vk.GetBufferMemoryRequirements(dev,buffer,&req);
        allocate(req,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,host);
        VK(BindBufferMemory(dev,buffer,host,0));
        VK(MapMemory(dev,host,0,VK_WHOLE_SIZE,0,&mapped));
    }
    void upload(const Image& img,const Rect* dirty,int n) {
        const Rect all{0,0,img.width,img.height};
        if (refresh || n<0) { dirty=&all; n=1; }
        bool copied=false;
        for (int i=0;i<n;++i) {
            auto r=dirty[i];
            if (!detail::clip(img,r.x,r.y,r.w,r.h)) continue;
            const size_t x=static_cast<size_t>(r.x);
            for (int row=0;row<r.h;++row) {
                const size_t y=static_cast<size_t>(r.y+row);
                std::memcpy(static_cast<uint32_t*>(mapped)+y*picture.w+x,
                    img.pixels+y*static_cast<size_t>(img.stride)+x,static_cast<size_t>(r.w)*4);
            }
            // Consecutive dirty regions may overlap.
            barrier(cmd,picture.image,copied ? dst : (refresh ? discard : src),dst);
            VkBufferImageCopy box{};
            box.bufferOffset=(VkDeviceSize(r.y)*picture.w+x)*4;
            box.bufferRowLength=picture.w;
            box.imageSubresource=layer;
            box.imageOffset={r.x,r.y,0};
            box.imageExtent={uint32_t(r.w),uint32_t(r.h),1};
            vk.CmdCopyBufferToImage(cmd,buffer,picture.image,dst,1,&box);
            copied=true;
        }
        if (copied) barrier(cmd,picture.image,dst,src);
    }
    void draw(VkImage target,int w,int h,uint32_t fill) {
        const bool crop=uint32_t(w)>extent.width || uint32_t(h)>extent.height;
        barrier(cmd,target,discard,dst);
        if (uint32_t(w)<extent.width || uint32_t(h)<extent.height) {
            VkClearColorValue color{};
            for (int i=0;i<3;++i)
                color.float32[i]=static_cast<float>((fill>>(16-8*i))&255u)/255.0f;
            color.float32[3]=1.0f;
            vk.CmdClearColorImage(cmd,target,dst,&color,1,&range);
            barrier(cmd,target,dst,dst);
        }
        // Scale first, then crop. Shrinking the blit destination would change sampling.
        if (crop) {
            if (scaled.w!=uint32_t(w) || scaled.h!=uint32_t(h) || scaled.format!=format)
                scaled.make(uint32_t(w),uint32_t(h),format);
            barrier(cmd,scaled.image,discard,dst);
        }
        VkImageBlit blit{};
        blit.srcSubresource=blit.dstSubresource=layer;
        blit.srcOffsets[1]={int32_t(picture.w),int32_t(picture.h),1};
        blit.dstOffsets[1]={w,h,1};
        vk.CmdBlitImage(cmd,picture.image,src,crop ? scaled.image : target,dst,1,&blit,VK_FILTER_NEAREST);
        if (crop) {
            barrier(cmd,scaled.image,dst,src);
            VkImageCopy copy{};
            copy.srcSubresource=copy.dstSubresource=layer;
            copy.extent={std::min(uint32_t(w),extent.width),std::min(uint32_t(h),extent.height),1};
            vk.CmdCopyImage(cmd,scaled.image,src,target,dst,1,&copy);
        }
        barrier(cmd,target,dst,visible);
    }
public:
    explicit View(Target h):window(h){}
    ~View() override {
        retire();
        if (acquired) vk.DestroyFence(dev,acquired,nullptr);
        if (pool) vk.DestroyCommandPool(dev,pool,nullptr);
        freeBuffer();
        if (surface) vk.DestroySurfaceKHR(instance,surface,nullptr);
    }
    void openSurface() {
#ifdef _WIN32
        auto sc=init<VkWin32SurfaceCreateInfoKHR>(VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR);
        sc.hwnd=window; sc.hinstance=GetModuleHandleW(nullptr);
        VK(CreateWin32SurfaceKHR(instance,&sc,nullptr,&surface));
#else
        auto sc=init<VkXcbSurfaceCreateInfoKHR>(VK_STRUCTURE_TYPE_XCB_SURFACE_CREATE_INFO_KHR);
        sc.connection=static_cast<xcb_connection_t*>(window.connection); sc.window=window.window;
        VK(CreateXcbSurfaceKHR(instance,&sc,nullptr,&surface));
#endif
        VkBool32 supported=VK_FALSE;
        VK(GetPhysicalDeviceSurfaceSupportKHR(gpu,family,surface,&supported));
        if (!supported) throw Failure{VK_ERROR_FEATURE_NOT_PRESENT,"surface presentation"};
    }
    void open() {
        openSurface();
        auto pc=init<VkCommandPoolCreateInfo>(VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
        pc.queueFamilyIndex=family;
        VK(CreateCommandPool(dev,&pc,nullptr,&pool));
        auto alloc=init<VkCommandBufferAllocateInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO);
        alloc.commandPool=pool; alloc.commandBufferCount=1;
        VK(AllocateCommandBuffers(dev,&alloc,&cmd));
        auto fi=init<VkFenceCreateInfo>(VK_STRUCTURE_TYPE_FENCE_CREATE_INFO);
        VK(CreateFence(dev,&fi,nullptr,&acquired));
    }
    Result present(const Image& img,int w,int h,const Rect* dirty,int n,uint32_t fill) override {
        int clientW=0, clientH=0;
        if (!clientSize(window,clientW,clientH)) return Result::Failed;
        if (clientW<=0 || clientH<=0 || !img.pixels || img.width<=0 || img.height<=0) {
            refresh=true; return Result::Ok;
        }
        if (!detail::valid(img,w,h,dirty,n)) return Result::Failed;
        const auto cw=uint32_t(clientW), ch=uint32_t(clientH);
        for (int attempt=0;attempt<2;++attempt) try {
            if (!surface) openSurface();
            if (!chain || cw!=extent.width || ch!=extent.height) resize(cw,ch);
            if (!chain) return Result::Ok;
            storage(uint32_t(img.width),uint32_t(img.height));
            VK(ResetCommandPool(dev,pool,0));
            auto begin=init<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
            VK(BeginCommandBuffer(cmd,&begin));
            upload(img,dirty,n);
            uint32_t index=0;
            VK(ResetFences(dev,1,&acquired));
            const auto a=vk.AcquireNextImageKHR(dev,chain,1000000000ULL,VK_NULL_HANDLE,acquired,&index);
            if (a!=VK_SUBOPTIMAL_KHR) check(a,"acquire");
            VK(WaitForFences(dev,1,&acquired,VK_TRUE,UINT64_MAX));
            draw(images.at(index),w,h,fill);
            VK(EndCommandBuffer(cmd));
            auto submit=init<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
            submit.commandBufferCount=1; submit.pCommandBuffers=&cmd;
            VK(QueueSubmit(queue,1,&submit,VK_NULL_HANDLE));
            // Deliberately synchronous baseline: no per-image semaphore reuse hazards.
            VK(QueueWaitIdle(queue));
            auto p=init<VkPresentInfoKHR>(VK_STRUCTURE_TYPE_PRESENT_INFO_KHR);
            p.swapchainCount=1; p.pSwapchains=&chain; p.pImageIndices=&index;
            const auto shown=vk.QueuePresentKHR(queue,&p);
            if (shown!=VK_SUBOPTIMAL_KHR) check(shown,"present");
            refresh=false;
            if (shown==VK_SUBOPTIMAL_KHR || a==VK_SUBOPTIMAL_KHR) retire();
            return Result::Ok;
        } catch (Failure f) {
            retire();
            if (f.code==VK_ERROR_SURFACE_LOST_KHR) {
                if (surface) vk.DestroySurfaceKHR(instance,surface,nullptr);
                surface={};
                if (!attempt && alive(window)) continue;
            }
            if (f.code==VK_ERROR_OUT_OF_DATE_KHR && !attempt) continue;
            std::fprintf(stderr,"Vulkan: %s\n",explain(f).c_str());
            return f.code==VK_ERROR_DEVICE_LOST ? Result::DeviceLost : Result::Failed;
        }
        return Result::Failed;
    }
};
}
void stop() {
    if (dev && vk.DestroyDevice) vk.DestroyDevice(dev,nullptr);
    if (instance && vk.DestroyInstance) vk.DestroyInstance(instance,nullptr);
    dev={}; instance={}; gpu={}; queue={}; vk={};
#ifdef _WIN32
    if (dll) FreeLibrary(dll);
#else
    if (dll) dlclose(dll);
#endif
    dll=nullptr; description.clear();
}
bool start(bool software,std::string& why) {
    try { if (boot(software,why)) return true; }
    catch (Failure f) { why=explain(f); }
    stop(); return false;
}
const char* info() { return description.c_str(); }
Presenter* createPresenter(void* target,std::string& why) {
#ifdef _WIN32
    const Target hwnd=static_cast<HWND>(target);
#else
    const Target hwnd=target ? *static_cast<const NativeXcb*>(target) : Target{};
#endif
    if (!dev || !alive(hwnd)) { why="invalid Vulkan device or window"; return nullptr; }
    auto view=std::make_unique<View>(hwnd);
    try { view->open(); return view.release(); }
    catch (Failure f) { why=explain(f); return nullptr; }
}
}
