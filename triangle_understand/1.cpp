#include <iostream>
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <fstream>
#include <vulkan/vulkan_core.h>

#ifdef NDEBUG
#define enableValidationLayers  false
#else
#define enableValidationLayers  true
#endif

class triangle{
    private :

        // like globle varible but for class and inside class only

        std::vector<const char*> validationLayers = {"VK_LAYER_KHRONOS_validation"};

        GLFWwindow* window;
        VkInstance instance;
        VkDebugUtilsMessengerEXT debugMessenger;
        VkSurfaceKHR surface;
        VkPhysicalDevice physicalDevice;
        VkDevice device;
        VkQueue graphicsQueue;
        VkQueue presentQueue;
        VkSwapchainKHR swapchain;
        std::vector<VkImage> swapchainImages;
        VkFormat swapchainImageFormat;
        VkExtent2D swapchainExtent;
        std::vector<VkImageView> swapchainImageViews;
        VkRenderPass renderPass;
        VkPipelineLayout pipelineLayout;
        VkPipeline graphicsPipeline;
        std::vector<VkFramebuffer> swapchainFramebuffers;
        VkCommandPool commandPool;
        VkCommandBuffer commandBuffer;
        VkSemaphore imageAvailableSemaphore;
        VkSemaphore renderFinishedSemaphore;
        VkFence inFlightFence;
        VkBuffer vertexBuffer;
        VkDeviceMemory vertexBufferMemory;

        struct SwapchainSupportDetails {
            VkSurfaceCapabilitiesKHR capabilities;
            std::vector<VkSurfaceFormatKHR> formats;
            std::vector<VkPresentModeKHR> presentModes;
        };

        struct QueueFamilyIndices {
            uint32_t graphicsFamily;
            uint32_t presentFamily;
            bool graphicsHasValue = false;
            bool presentHasValue = false;
            bool isComplete() {return graphicsHasValue && presentHasValue; }
        };



        // initializing the glfw
        void glfw_init() ;

        static void key_callback(GLFWwindow*,int,int,int,int);

        // initializing vulkan
        void vulkan_init() ;

        // this functin is calle dby validation layer if it detects error
        static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageseverity, VkDebugUtilsMessageTypeFlagsEXT messageType,const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData);

        //we are getting a address to out DebugUtilsMessengerEXT extension in out system so we can use it
        VkResult CreateDebugUtilsMessengerExt(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,const VkAllocationCallbacks* pAllocator,VkDebugUtilsMessengerEXT* pDebugMessenger);

        // we jere call functions to create physical device ,logical device, swapchain, image views , pipeline,framebuffers, commandbufffer , command pool , vertex buffer
        void vulkan_stuff();

        // this following function will be used to go though the vulkan capable devices from out system and chose one and many as per design of the prgroam
        void pick_physical_device();

        QueueFamilyIndices find_queue_families();

        // create a logical device to work with physcal device , to my knowledge it is like a handle but for hardware
        void create_logical_device(QueueFamilyIndices indices);

        void create_swapchain();

        SwapchainSupportDetails query_swapchain_support();

        VkSurfaceFormatKHR choose_swapchain_format(const std::vector<VkSurfaceFormatKHR>& formats);

        VkPresentModeKHR choose_swapchain_present_mode(const std::vector<VkPresentModeKHR>& modes);

        VkExtent2D choose_swapchain_extent(const VkSurfaceCapabilitiesKHR& caps) ;

        void create_image_views();

        void create_render_pass();

        void create_pipeline_layout();

        void create_graphics_pipeline();

        // read shader files
        static std::vector<char> read_file(const std::string& filename) ;

        VkShaderModule create_shader_module(const std::vector<char>& code);

        void create_framebuffers();

        void create_command_pool();

        void create_command_buffer();

        void create_sync_objects();

        void create_vertex_buffer();

        uint32_t find_memory_type(uint32_t,VkMemoryPropertyFlags);

        // it will contain the loop that keeps the window running
        void main_function();

        void draw_frame();

        void record_command_buffer(uint32_t);

        // free all the memory used aboved
        void cleanup();

        void DestroyDebugUtilsMessengerEXT(VkInstance,VkDebugUtilsMessengerEXT,const VkAllocationCallbacks*);

    public :
        void run() {
            glfw_init();
            vulkan_init();
            vulkan_stuff();

            main_function();

            cleanup();
        }
};

void triangle::glfw_init() {

    // initializes glfw , sets up glfw internal state which i dont know what are they
    if(glfwInit()!=GLFW_TRUE){ // or just !glfInit() could also work
        std::cerr<<"glfwInit() failed"<<std::endl;
        exit(1);
    }

    // GLFW_CLIEN_API controls should creating window create some opengl context
    // GLFW_NO_API tell not to create opengl context since we are doing vulkan
    glfwWindowHint(GLFW_CLIENT_API,GLFW_NO_API);

    // creates a window handle by internally caling platform specific libraries
    window = glfwCreateWindow(800,800,"vulkan",nullptr,nullptr);
    if(!window) std::cerr<<("window creation failed")<<std::endl;

    glfwShowWindow(window);
    glfwFocusWindow(window);

    glfwSetKeyCallback(window,key_callback);
}

void triangle::key_callback(GLFWwindow* window,int key,int scancode, int action,int mods){

    if (key == GLFW_KEY_ENTER && action == GLFW_PRESS){
        std::cout<<"key pressed enter"<<std::endl;
    }
}

void triangle::vulkan_init(){

            // creating metadata for out application and it defines the version of vulkan api we target
            VkApplicationInfo appInfo{};
            appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
            appInfo.pApplicationName = "hellow triangle";
            appInfo.applicationVersion = VK_MAKE_VERSION(1,0,0);
            appInfo.pEngineName = "No Engine";
            appInfo.apiVersion = VK_API_VERSION_1_3;

            // vector to store extensions and validationLayers so its easier to handle
            std::vector<const char*> extensions = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME};

            // now getting required extensions for vulkan to work with glfw
            uint32_t glfwExtCount = 0;
            const char** glfwExts = glfwGetRequiredInstanceExtensions(&glfwExtCount);
            for(int i = 0 ; i<glfwExtCount ; i++){
                extensions.push_back(glfwExts[i]);
            }

            // since VK_LAYER_KHRONOS_validation is external and u need to install it using vulkan sdk we should test if the system has it or not
            uint32_t layerCount;
            vkEnumerateInstanceLayerProperties(&layerCount,nullptr);
            std::vector<VkLayerProperties> availableLayers(layerCount);
            vkEnumerateInstanceLayerProperties(&layerCount,availableLayers.data());

            bool found = false;
            for(const auto layer: availableLayers){
                if(strcmp(layer.layerName,"VK_LAYER_KHRONOS_validation")==0){
                    found = true;
                }
            }
            if(!found){
                std::cerr<<"couldn't find VK_LAYER_KHRONOS_validation layer"<<std::endl;
                exit(1);
            }

            //now preparing the debug callback for the instnace
            VkDebugUtilsMessengerCreateInfoEXT messengerInfo{};
            messengerInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
            messengerInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT ;
            messengerInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT ;
            messengerInfo.pfnUserCallback = debugCallback;

            // create data to help create a vulkan instance , it bundles app info, layers and instance extension needed to enable
            VkInstanceCreateInfo createInfo{};
            createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
            createInfo.pApplicationInfo = &appInfo;
            createInfo.enabledExtensionCount = (uint32_t) extensions.size();
            createInfo.ppEnabledExtensionNames = extensions.data();
            createInfo.enabledLayerCount = (uint32_t) validationLayers.size();
            createInfo.ppEnabledLayerNames = validationLayers.data();
            createInfo.pNext = &messengerInfo;

            // now creating a instance/handle, load the drivers with provided layers/extensions
            if(vkCreateInstance(&createInfo,nullptr,&instance) != VK_SUCCESS) {
                std::cerr<<"failed to create instance"<<std::endl;
            }
            // we already gave debug messenger info in pNext in instance but here we are getting a handle so we can later destroy it
            if(enableValidationLayers) {
                CreateDebugUtilsMessengerExt(instance,&messengerInfo,nullptr,&debugMessenger);
            }

            // creating a surface for the window
            if(glfwCreateWindowSurface(instance,window,nullptr,&surface)!= VK_SUCCESS) {
                std::cerr<<"failed to create surface"<<std::endl;
                vkDestroyInstance(instance, nullptr);
                glfwDestroyWindow(window);
                glfwTerminate();
                exit(1);
            }
        }

VKAPI_ATTR VkBool32 VKAPI_CALL triangle::debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageseverity,VkDebugUtilsMessageTypeFlagsEXT messageType,const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,void* pUserData){
    // i think we are doing this so we can tell how the error from validation layer should be presented
    std::cerr << "[VALIDATION]" << pCallbackData->pMessage<< std::endl;
    return VK_FALSE;
}

VkResult triangle::CreateDebugUtilsMessengerExt(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,const VkAllocationCallbacks* pAllocator,VkDebugUtilsMessengerEXT* pDebugMessenger) {
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance,"vkCreateDebugUtilsMessengerEXT");
    if(func) return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
    return VK_ERROR_EXTENSION_NOT_PRESENT;
}

void triangle::vulkan_stuff() {
    //lets pick a physical device, yes intel uhd
    pick_physical_device();
    QueueFamilyIndices indices = find_queue_families();

    create_logical_device(indices);

    create_swapchain();

    create_image_views();

    create_render_pass();

    create_pipeline_layout();

    create_graphics_pipeline();

    create_framebuffers();

    create_command_pool();

    create_command_buffer();

    create_sync_objects();

    create_vertex_buffer();

}

void triangle::pick_physical_device(){
    uint32_t count=0;
    vkEnumeratePhysicalDevices(instance, &count,nullptr);
    if(count==0){
        std::cerr<<"no vulkan capable GPU fount"<<std::endl;
        exit(1);
    }
    std::vector<VkPhysicalDevice> devices(count);
    vkEnumeratePhysicalDevices(instance,&count,devices.data());

    //this is so we can still work with integrated gpu if we dont have  descrete gpu
    physicalDevice = VK_NULL_HANDLE;

    for(const auto& dev : devices) {
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(dev,&props);

        // prefer a discrete GPU
        if(props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
            physicalDevice = dev;
            break;
        }
    }
    //fallback : just pick the first one , integrated , virtual or cpu we select the first one
    if(physicalDevice == VK_NULL_HANDLE)
        physicalDevice = devices[0];

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(physicalDevice,&props);
    std::cout<<"using GPU " << props.deviceName << std::endl;
}

triangle::QueueFamilyIndices triangle::find_queue_families() {

    QueueFamilyIndices indices;
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice,&queueFamilyCount,nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice,&queueFamilyCount,queueFamilies.data());

    int i = 0;
    for(const auto& queueFamily:queueFamilies) {
        if(queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
            indices.graphicsFamily = i, indices.graphicsHasValue = true;

        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice,i,surface,&presentSupport);
        if(presentSupport)
            indices.presentFamily = i, indices.presentHasValue = true;

        if(indices.isComplete()) break;
        i++;
    }
    return indices;
}

void triangle::create_logical_device(QueueFamilyIndices indices){
// we are describing each queue family we want
    float queuePriority = 1.0f;

    //graphics queue
    VkDeviceQueueCreateInfo graphicsQueueInfo{};
    graphicsQueueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    graphicsQueueInfo.queueFamilyIndex = indices.graphicsFamily;
    graphicsQueueInfo.queueCount = 1;
    graphicsQueueInfo.pQueuePriorities = &queuePriority;

    // present queue
    VkDeviceQueueCreateInfo presentQueueInfo{};
    presentQueueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    presentQueueInfo.queueFamilyIndex = indices.presentFamily;
    presentQueueInfo.queueCount = 1;
    presentQueueInfo.pQueuePriorities = &queuePriority;

    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
    queueCreateInfos.push_back(graphicsQueueInfo);
    // avoid duplicates if graphics and present are the same family
    if(indices.graphicsFamily != indices.presentFamily)
        queueCreateInfos.push_back(presentQueueInfo);

    // device features (none for now)
    VkPhysicalDeviceFeatures deviceFeatures{};

    // device extensions (swapchain)
    const std::vector<const char*> deviceExtensions = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

    // fill vkDeviceCreateInfo
    VkDeviceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.pEnabledFeatures = &deviceFeatures;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();

    //validationlayers on the device too
    if(enableValidationLayers){
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();
    }

    //create
    if(vkCreateDevice(physicalDevice,&createInfo,nullptr,&device) != VK_SUCCESS) {
        std::cerr<<"failed to create logical device"<<std::endl;
        exit(1);
    }

    // get queue handles
    vkGetDeviceQueue(device,indices.graphicsFamily,0,&graphicsQueue);
    vkGetDeviceQueue(device,indices.presentFamily,0,&presentQueue);


}

void triangle::create_swapchain() {
    SwapchainSupportDetails details  = query_swapchain_support();
    VkSurfaceFormatKHR format = choose_swapchain_format(details.formats);
    VkPresentModeKHR presentMode = choose_swapchain_present_mode(details.presentModes);
    VkExtent2D extent = choose_swapchain_extent(details.capabilities);

    // image count:min + 1 (always avoid waiting)
    uint32_t imageCount = details.capabilities.minImageCount +1;
    if(details.capabilities.maxImageCount > 0 && imageCount > details.capabilities.maxImageCount)
        imageCount = details.capabilities.maxImageCount;

    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = surface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = format.format;
    createInfo.imageColorSpace = format.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    QueueFamilyIndices indices = find_queue_families();
    uint32_t queueFamilyIndices[] ={ indices.graphicsFamily,indices.presentFamily};
    if(indices.graphicsFamily != indices.presentFamily) {
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamilyIndices;
    }else{
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }
    createInfo.preTransform = details.capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = VK_NULL_HANDLE;

    if(vkCreateSwapchainKHR(device,&createInfo,nullptr,&swapchain) != VK_SUCCESS) {
        std::cerr<<"failed to create swapchain" <<std::endl;
        exit(1);
    }

    // retrice image handles
    vkGetSwapchainImagesKHR(device,swapchain,&imageCount,nullptr);
    swapchainImages.resize(imageCount);
    vkGetSwapchainImagesKHR(device,swapchain,&imageCount,swapchainImages.data());

    swapchainImageFormat = format.format;
    swapchainExtent = extent;

}

triangle::SwapchainSupportDetails  triangle::query_swapchain_support() {
    SwapchainSupportDetails details;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice,surface,&details.capabilities);

    uint32_t formatCount=0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice,surface,&formatCount,nullptr);
    if(formatCount) {
        details.formats.resize(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice,surface,&formatCount,details.formats.data());
    }

    uint32_t presentModeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice,surface,&presentModeCount,nullptr);
    if(presentModeCount) {
        details.presentModes.resize(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice,surface,&presentModeCount,details.presentModes.data());
    }
    return details;
}

VkPresentModeKHR triangle::choose_swapchain_present_mode(const std::vector<VkPresentModeKHR>& modes){
    for(const auto& mode: modes) {
        if(mode == VK_PRESENT_MODE_MAILBOX_KHR)
            return mode;
    }
    return VK_PRESENT_MODE_FIFO_KHR;
}

VkSurfaceFormatKHR triangle::choose_swapchain_format(const std::vector<VkSurfaceFormatKHR> &formats) {
    for(const auto& fmt :formats) {
        if(fmt.format == VK_FORMAT_B8G8R8A8_SRGB && fmt.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        return fmt;
    }
    return formats[0];
}

VkExtent2D triangle::choose_swapchain_extent(const VkSurfaceCapabilitiesKHR& caps) {
    if(caps.currentExtent.width != UINT32_MAX)
        return caps.currentExtent;

    int width,height;
    glfwGetFramebufferSize(window,&width,&height);
    VkExtent2D extent = {static_cast<uint32_t>(width),static_cast<uint32_t>(height)};
    extent.width = std::clamp(extent.width,caps.minImageExtent.width,caps.maxImageExtent.width);
    extent.height = std::clamp(extent.height,caps.minImageExtent.height,caps.maxImageExtent.height);
    return extent;
}

void triangle::create_image_views() {
    swapchainImageViews.resize(swapchainImages.size());

    for(size_t i = 0 ; i<swapchainImages.size(); i++) {
        VkImageViewCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        createInfo.image = swapchainImages[i];
        createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        createInfo.format = swapchainImageFormat;

        createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        createInfo.subresourceRange.baseMipLevel = 0;
        createInfo.subresourceRange.levelCount = 1;
        createInfo.subresourceRange.baseArrayLayer = 0;
        createInfo.subresourceRange.layerCount = 1;

    if(vkCreateImageView(device,&createInfo,nullptr,&swapchainImageViews[i]) != VK_SUCCESS){
        std::cerr<<"failed to create image view" << std::endl;
        exit(1);
    }
    }
}

void triangle::create_render_pass(){
    //describe the color attachment
    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = swapchainImageFormat;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    //descrive the subpasses
    VkAttachmentReference colorAttachmentRef{};
    colorAttachmentRef.attachment = 0;
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorAttachmentRef;

    // subpass dependency (wait for the swapchain to aquire the image)
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    // assemble the rener pass;
    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = 1;
    renderPassInfo.pAttachments = &colorAttachment;
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &dependency;

    if(vkCreateRenderPass(device,&renderPassInfo,nullptr,&renderPass)!= VK_SUCCESS) {
        std::cerr<< " failed ot create render pass"<< std::endl;
        exit(1);
    }

}

void triangle::create_pipeline_layout(){
    VkPipelineLayoutCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    vkCreatePipelineLayout(device,&info,nullptr,&pipelineLayout);
}

void triangle::create_graphics_pipeline() {
    auto vertCode = read_file("shaders/shader.vert.spv");
    auto fragCode = read_file("shaders/shader.frag.spv");
    VkShaderModule vertModule = create_shader_module(vertCode);
    VkShaderModule fragModule = create_shader_module(fragCode);

    VkPipelineShaderStageCreateInfo vertStage{};
    vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertStage.module = vertModule;
    vertStage.pName = "main";

    VkPipelineShaderStageCreateInfo fragStage{};
    fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragStage.module = fragModule;
    fragStage.pName = "main";

    VkPipelineShaderStageCreateInfo stages[] = {vertStage,fragStage};

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(float) * 5;
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attributes[2]{};
    attributes[0].binding = 0;attributes[0].location = 0;
    attributes[0].format = VK_FORMAT_R32G32_SFLOAT; attributes[0].offset = sizeof(float) * 2;
    attributes[1].binding = 0; attributes[1].location = 1;
    attributes[1].format = VK_FORMAT_R32G32B32_SFLOAT; attributes[1].offset = sizeof(float) * 2;

    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 2;
    vertexInput.pVertexAttributeDescriptions = attributes;

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport viewport{};
    viewport.x = 0; viewport.y = 0;
    viewport.width = (float)swapchainExtent.width;
    viewport.height = (float)swapchainExtent.height;
    viewport.minDepth = 0; viewport.maxDepth = 1;

    VkRect2D scissor{};
    scissor.offset = {0,0};
    scissor.extent = swapchainExtent;

    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;

    VkPipelineRasterizationStateCreateInfo rasterizer{};
    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
    rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
    rasterizer.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisampling{};
    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT ;
    colorBlendAttachment.blendEnable = VK_FALSE;

    VkPipelineColorBlendStateCreateInfo colorBlending{};
    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    VkGraphicsPipelineCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    info.stageCount = 2;
    info.pStages = stages;
    info.pVertexInputState = &vertexInput;
    info.pInputAssemblyState = &inputAssembly;
    info.pViewportState = &viewportState;
    info.pRasterizationState = &rasterizer;
    info.pMultisampleState = &multisampling;
    info.pColorBlendState = &colorBlending;
    info.layout = pipelineLayout;
    info.renderPass = renderPass;
    info.subpass = 0;

    vkCreateGraphicsPipelines(device,VK_NULL_HANDLE,1,&info,nullptr,&graphicsPipeline);

    vkDestroyShaderModule(device,vertModule,nullptr);
    vkDestroyShaderModule(device,fragModule,nullptr);
}

std::vector<char> triangle::read_file(const std::string& filename) {
    std::ifstream file(filename,std::ios::ate | std::ios::binary);
    size_t fileSize = (size_t)file.tellg();
    std::vector<char> buffer(fileSize);
    file.seekg(0);
    file.read(buffer.data(),fileSize);
    file.close();
    return buffer;
}

VkShaderModule triangle::create_shader_module(const std::vector<char>& code) {
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = code.size();
    info.pCode = reinterpret_cast<const uint32_t*>(code.data());
    VkShaderModule module;
    vkCreateShaderModule(device,&info,nullptr,&module);
    return module;
}

void triangle::create_framebuffers(){
    swapchainFramebuffers.resize(swapchainImageViews.size());
    for(size_t i = 0; i<swapchainImageViews.size();i++){
        VkFramebufferCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        info.renderPass = renderPass;
        info.attachmentCount = 1;
        info.pAttachments = &swapchainImageViews[i];
        info.width = swapchainExtent.width;
        info.height = swapchainExtent.height;
        info.layers = 1;
        vkCreateFramebuffer(device,&info,nullptr,&swapchainFramebuffers[i]);
    }
}

void triangle::create_command_pool(){
    QueueFamilyIndices indices = find_queue_families();
    VkCommandPoolCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    info.queueFamilyIndex=indices.graphicsFamily;
    vkCreateCommandPool(device,&info,nullptr,&commandPool);
}

void triangle::create_command_buffer(){
    VkCommandBufferAllocateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    info.commandPool = commandPool;
    info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    info.commandBufferCount = 1;
    vkAllocateCommandBuffers(device,&info,&commandBuffer);
}

void triangle::create_sync_objects(){
    VkSemaphoreCreateInfo semInfo{};
    semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    vkCreateSemaphore(device,&semInfo,nullptr,&imageAvailableSemaphore);
    vkCreateSemaphore(device,&semInfo,nullptr,&renderFinishedSemaphore);
    vkCreateFence(device,&fenceInfo,nullptr,&inFlightFence);

}

void triangle::create_vertex_buffer() {
    struct vertex {float pos[2];float color[3];};
    const std::vector<vertex> vertices = {
        {{-0.5f,-0.5f},{1.0f,0.0f,0.0f}},
        {{ 0.5f,-0.5f},{0.0f,1.0f,0.0f}},
        {{ 0.0f, 0.5f},{0.0f,0.0f,1.0f}},
    };
    VkDeviceSize size = sizeof(vertices[0])*vertices.size();

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = size;
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    vkCreateBuffer(device,&bufferInfo,nullptr,&vertexBuffer);

    VkMemoryRequirements memReq;
    vkGetBufferMemoryRequirements(device,vertexBuffer,&memReq);

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memReq.size;
    allocInfo.memoryTypeIndex = find_memory_type(memReq.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    vkAllocateMemory(device,&allocInfo,nullptr,&vertexBufferMemory);

    vkBindBufferMemory(device,vertexBuffer,vertexBufferMemory,0);

    void* data;
    vkMapMemory(device,vertexBufferMemory,0,size,0,&data);
    memcpy(data,vertices.data(),(size_t)size);
    vkUnmapMemory(device,vertexBufferMemory);
}

uint32_t triangle::find_memory_type(uint32_t typeFIlter,VkMemoryPropertyFlags properties) {
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice,&memProps);
    for(uint32_t i = 0; i<memProps.memoryTypeCount ;i++) {
        if((typeFIlter & (1<<i)) && (memProps.memoryTypes[i].propertyFlags & properties) == properties)
            return i;
    }
    exit(1);
}

void triangle::main_function(){

    while(!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        draw_frame();
    }
}

void triangle::draw_frame(){
    vkWaitForFences(device,1,&inFlightFence,VK_TRUE,UINT64_MAX);
    vkResetFences(device,1,&inFlightFence);

    uint32_t imageIndex;
    vkAcquireNextImageKHR(device,swapchain,UINT64_MAX,imageAvailableSemaphore,VK_NULL_HANDLE,&imageIndex);
    vkResetCommandBuffer(commandBuffer,0);
    record_command_buffer(imageIndex);

    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &imageAvailableSemaphore;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &renderFinishedSemaphore;

    vkQueueSubmit(graphicsQueue,1,&submitInfo,inFlightFence);

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderFinishedSemaphore;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &swapchain;
    presentInfo.pImageIndices = &imageIndex;

    vkQueuePresentKHR(presentQueue,&presentInfo);
}

void triangle::record_command_buffer(uint32_t imageIndex){
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    VkClearValue clearColor = {{{0.0f,0.0f,0.0f,1.0f}}};

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = renderPass;
    renderPassInfo.framebuffer = swapchainFramebuffers[imageIndex];
    renderPassInfo.renderArea.offset = {0,0};
    renderPassInfo.renderArea.extent = swapchainExtent;
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearColor;

    vkBeginCommandBuffer(commandBuffer,&beginInfo);
    vkCmdBeginRenderPass(commandBuffer,&renderPassInfo,VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(commandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,graphicsPipeline);
    VkBuffer vertexBuffers[] = { vertexBuffer };
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(commandBuffer,0,1,vertexBuffers,offsets);
    vkCmdDraw(commandBuffer,3,1,0,0);
    vkCmdEndRenderPass(commandBuffer);
    vkEndCommandBuffer(commandBuffer);

}


void triangle::cleanup() {

    vkDeviceWaitIdle(device);

    vkDestroyBuffer(device,vertexBuffer,nullptr);
    vkFreeMemory(device,vertexBufferMemory,nullptr);

    vkDestroySemaphore(device,renderFinishedSemaphore, nullptr);
    vkDestroySemaphore(device,imageAvailableSemaphore,nullptr);
    vkDestroyFence(device,inFlightFence,nullptr);
    vkDestroyCommandPool(device,commandPool,nullptr);

    for(auto fb : swapchainFramebuffers)
        vkDestroyFramebuffer(device,fb,nullptr);

    vkDestroyPipeline(device,graphicsPipeline,nullptr);
    vkDestroyPipelineLayout(device,pipelineLayout,nullptr);
    vkDestroyRenderPass(device,renderPass, nullptr);
    for(auto imageView : swapchainImageViews){
        vkDestroyImageView(device, imageView, nullptr);
    }
    vkDestroySwapchainKHR(device,swapchain,nullptr);
    vkDestroyDevice(device,nullptr);
    vkDestroySurfaceKHR(instance,surface,nullptr);
    DestroyDebugUtilsMessengerEXT(instance,debugMessenger,nullptr);
    vkDestroyInstance(instance,nullptr);
    glfwDestroyWindow(window);
    glfwTerminate();
}

void triangle::DestroyDebugUtilsMessengerEXT(VkInstance instance,VkDebugUtilsMessengerEXT debugMessenger, const VkAllocationCallbacks* pAllocator){

    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance,"vkDestroyDebugUtilsMessengerEXT");
    if(func) func(instance,debugMessenger,pAllocator);
}

int main() {

    std::cout<<"creating object of triangle class"<<std::endl;
    triangle object;
    std::cout<<"calling run method by object"<<std::endl;
    object.run();

    return 0;
}
