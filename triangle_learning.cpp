#include <vulkan/vulkan_core.h>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <string.h>
#include <algorithm>
#include <fstream>
#include <cstdint>


// global variable
const std::vector<const char*> validationLayers = {
    "VK_LAYER_KHRONOS_validation"
};

// this is so the vaidationLayers are only present in building time without optimized compiling
#ifdef NDEBUG
const bool enableValidationLayers = false;
#else
const bool enableValidationLayers = true;
#endif

class Triangle_drawing{
    public:
        //this shows the order of function that gets executed in teh application
        void run(){
            glfw_init();
            vulkan_init();
            main_loop();
            cleanup();

        }
    private:
        // like global variable for each object
        GLFWwindow* window;
        VkInstance instance;
        VkSurfaceKHR surface;
        VkDebugUtilsMessengerEXT debugMessenger;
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
            bool isComplete() { return graphicsHasValue && presentHasValue; }
        };

    void glfw_init(){
            // this initializes GLFW
            if(!glfwInit()){
                std::cerr<<"failed to initialize GLFW"<< std::endl;
                exit(1);
            }
            // tell GLFW, we do not want OpenGl context but Vulkan
            glfwWindowHint(GLFW_CLIENT_API,GLFW_NO_API);
            // create a window
            window = glfwCreateWindow(800,600,"Learning graphics programming",NULL,NULL);
            if(!window) {
                std::cerr<<"failed to create window"<<std::endl;
                glfwTerminate();
                exit(1);
            }
            // first shows the window , second make it the focus window
            glfwShowWindow(window);
            glfwFocusWindow(window);
            // this function is used to tell glfw that the key_callback(function) is to be called for each events
            glfwSetKeyCallback(window, key_callback);

        }

    void vulkan_init(){
        // ask glfw what vulkan extensions it required for window
        uint32_t extCount = 0;
        const char** glfwExts = glfwGetRequiredInstanceExtensions(&extCount);

        // now we are creating new vector which will include all the needed extensions
        std::vector<const char*> extensions(glfwExts, glfwExts + extCount);
        if(enableValidationLayers)
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

        // this first gets all the installed extensions in out system
        bool found = false;
        uint32_t layerCount;
        vkEnumerateInstanceLayerProperties(&layerCount,nullptr);
        std::vector<VkLayerProperties> availableLayers(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount,availableLayers.data());
        // and now checks if we have avlidation extension
        for(const auto& layerProps : availableLayers) {
            if(strcmp(layerProps.layerName, "VK_LAYER_KHRONOS_validation") == 0)
                found = true;
        }
        if(!found){
            exit(1);
        }

        // appInfo is used to describe out application
        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "Learning graphics programming";
        appInfo.applicationVersion = VK_MAKE_VERSION(1,0,0);
        appInfo.pEngineName = "No Engine";
        appInfo.engineVersion = VK_MAKE_VERSION(1,0,0);
        appInfo.apiVersion = VK_API_VERSION_1_3;

        //createInfo is used to tell vulkan how to create out instance
        VkInstanceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        createInfo.ppEnabledExtensionNames = extensions.data();

        // i presume its like appInfo but for validation layer
        VkDebugUtilsMessengerCreateInfoEXT messengerInfo{};
        messengerInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        messengerInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT ;
        messengerInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                                    VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                                    VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        messengerInfo.pfnUserCallback = debugCallback;

        // adding the validation layer info to the vulkan instance info
        createInfo.enabledLayerCount = 1;
        createInfo.ppEnabledLayerNames = validationLayers.data();
        createInfo.pNext = &messengerInfo;
        // we create the messenger before creating instance because to catch error duirng the instance creation

        // create a vulkan instance using the above createInfo
        if(vkCreateInstance(&createInfo,nullptr,&instance) != VK_SUCCESS) {
            std::cerr<< "failed to create vulkan instance" << std::endl;
            glfwDestroyWindow(window);
            glfwTerminate();
            exit(1);
        }

        // we already gave debugt messenger info in pNext in instance but here we are getting a handle se we can later destory it
        if(enableValidationLayers) {
            CreateDebugUtilsMessengerExt(instance,&messengerInfo,nullptr,&debugMessenger);
        }

        // create a surface for the glfw window
        if(glfwCreateWindowSurface(instance,window,nullptr,&surface) != VK_SUCCESS) {
            std::cerr<<"failed to create surface"<<std::endl;
            vkDestroyInstance(instance,nullptr);
            glfwDestroyWindow(window);
            glfwTerminate();
            exit(1);
        }

        // these two user def function find hardware and select one needed
        pick_physical_device();
        QueueFamilyIndices indices = find_queue_families(physicalDevice);

        // this extension is used ot create logical device
        const std::vector<const char* > deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME};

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

    void main_loop(){
        // main loop
        // inpout hadeling and rednering all start here

        while(!glfwWindowShouldClose(window)) {
            // this gets the event queue from the os and updates the state for out window
            glfwPollEvents();
            // this is a way to get input too, its different then callback way , it gets executed every frame even if no input
            if(glfwGetKey(window,GLFW_KEY_ENTER) == GLFW_PRESS){
                std::cout<<"pressed enter"<<std::endl;
            }

            draw_frame();

        }
    }

    void cleanup(){
        // cleanup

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

    // to my knowledge, we are creating a function to give pointer to glfw , so the library can call out function
    // this function is called each tiem event is polled
    //  as the event from the queue replace the current window state this function is called for each event
    static void key_callback(GLFWwindow* window,int key, int scancode, int action , int mods){

        if(key == GLFW_KEY_ENTER && action == GLFW_PRESS){
            std::cout<<"key pressed"<<std::endl;
        }
    }

    // the following function is called by validation layer if it detect error
    static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
        // return VK_FALSE to "don't about" and VK_TRUE to "abort"
        VkDebugUtilsMessageSeverityFlagBitsEXT messageseverity,
        VkDebugUtilsMessageTypeFlagsEXT messageType,
        const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
        void* pUserData){
        std::cerr << "[VALIDATION] " << pCallbackData->pMessage << std::endl;
        return  VK_FALSE;
    }

    // what i know until now is it get the function address in memory because extension are not in a fixed address everytime or in every machine
    VkResult CreateDebugUtilsMessengerExt(
        VkInstance instance,
        const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
        const VkAllocationCallbacks* pAllocator,
        VkDebugUtilsMessengerEXT* pDebugMessenger) {
            // this is the function that gets the function address and we are typecasting so compiler will know actual size of data in that adderess
            auto func = (PFN_vkCreateDebugUtilsMessengerEXT) vkGetInstanceProcAddr(instance,"vkCreateDebugUtilsMessengerEXT");
            if(func) return func(instance,pCreateInfo,pAllocator,pDebugMessenger);
            return VK_ERROR_EXTENSION_NOT_PRESENT;
    }

    void DestroyDebugUtilsMessengerEXT(VkInstance instance,
        VkDebugUtilsMessengerEXT debugMessenger,
        const VkAllocationCallbacks* pAllocator){
            // here we are getting a function by their name and casting them to a identifyer and then we can call that
            auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance,"vkDestroyDebugUtilsMessengerEXT");
            if(func) func(instance, debugMessenger, pAllocator);
    }

    void pick_physical_device() {
        // here we will get all the vulkan capable gpu and chose one to work with or even many idk
        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices(instance,&deviceCount,nullptr);
        if(deviceCount == 0) {
            std::cerr << "no vulkan-capable GPU found" << std::endl;
            exit(1);
        }
        std::vector<VkPhysicalDevice> devices(deviceCount);
        vkEnumeratePhysicalDevices(instance,&deviceCount,devices.data());

        // this is so we can still work with integrated gpu if we dont have discrete gpu
        physicalDevice = VK_NULL_HANDLE;

        for(const auto& dev : devices) {
            VkPhysicalDeviceProperties props;
            vkGetPhysicalDeviceProperties(dev, &props);

            // prefer a discreate GPU
            if(props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU) {
                physicalDevice = dev;
                break;
            }
        }

        // fallback: just pick the first one
        // if we are using integrated , virtual gpu or cpu , we just select th efirst one
        if(physicalDevice == VK_NULL_HANDLE)
            physicalDevice = devices[0];

        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(physicalDevice,&props);
        std::cout << "using GPU: " << props.deviceName << std::endl;

    }

    QueueFamilyIndices find_queue_families(VkPhysicalDevice device) {
        // i still dont know much to write about it
        //  to my knowledge , its related to creating diff queue for graphics , compute , rendring , data transfer
        QueueFamilyIndices indices;
        uint32_t queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device,&queueFamilyCount,nullptr);
        std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
        vkGetPhysicalDeviceQueueFamilyProperties(device,&queueFamilyCount,queueFamilies.data());

        int i = 0;
        for(const auto& queueFamily:queueFamilies) {
            if(queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT)
                indices.graphicsFamily = i, indices.graphicsHasValue = true;

            VkBool32 presentSupport = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(device,i,surface,&presentSupport);
            if(presentSupport)
                indices.presentFamily = i , indices.presentHasValue = true;

            if(indices.isComplete()) break;
            i++;
        }
        return indices;
    }

    void create_logical_device(QueueFamilyIndices indices) {
        // i dont have much info about this too
        // but it says  we are describing each queue family we want
        float queuePriority = 1.0f;

        // graphics queue
        VkDeviceQueueCreateInfo graphicsQueueInfo{};
        graphicsQueueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        graphicsQueueInfo.queueFamilyIndex = indices.graphicsFamily;
        graphicsQueueInfo.queueCount = 1;
        graphicsQueueInfo.pQueuePriorities = &queuePriority;

        //present queue
        VkDeviceQueueCreateInfo presentQueueInfo{};
        presentQueueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        presentQueueInfo.queueFamilyIndex = indices.presentFamily;
        presentQueueInfo.queueCount = 1;
        presentQueueInfo.pQueuePriorities = &queuePriority;

        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
        queueCreateInfos.push_back(graphicsQueueInfo);
        //avoid duplicate if graphics and present are the same family
        if (indices.graphicsFamily != indices.presentFamily)
            queueCreateInfos.push_back(presentQueueInfo);

        // device features (none for now)
        VkPhysicalDeviceFeatures deviceFeatures{};

        // device extensions (swapchain)
        const std::vector<const char*> deviceExtensions = {
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };

        // fill VkDeviceCreateInfo
        VkDeviceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
        createInfo.pQueueCreateInfos = queueCreateInfos.data();
        createInfo.pEnabledFeatures = &deviceFeatures;
        createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
        createInfo.ppEnabledExtensionNames = deviceExtensions.data();

        // validation layers on the deviece too
        if(enableValidationLayers){
            createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
            createInfo.ppEnabledLayerNames = validationLayers.data();
        }

        // create
        if(vkCreateDevice(physicalDevice, &createInfo,nullptr, &device) != VK_SUCCESS ) {
            std::cerr << "failed to create logical device" <<std::endl;
            exit(1);
        }

        // get queue handles
        vkGetDeviceQueue(device,indices.graphicsFamily,0,&graphicsQueue);
        vkGetDeviceQueue(device,indices.presentFamily,0,&presentQueue);
    }

    void create_swapchain() {
        SwapchainSupportDetails details = query_swapchain_support(physicalDevice);
        VkSurfaceFormatKHR format = choose_swapchain_format(details.formats);
        VkPresentModeKHR presentMode = choose_swapchain_present_mode(details.presentModes);
        VkExtent2D extent = choose_swapchain_extent(details.capabilities);

        // image count: mint + 1 (avoid always waiting)
        uint32_t imageCount = details.capabilities.minImageCount + 1;
        if (details.capabilities.maxImageCount > 0 && imageCount > details.capabilities.maxImageCount)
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

        QueueFamilyIndices indices = find_queue_families(physicalDevice);
        uint32_t queueFamilyIndices[] = { indices.graphicsFamily,indices.presentFamily};
        if(indices.graphicsFamily != indices.presentFamily) {
            createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            createInfo.queueFamilyIndexCount = 2;
            createInfo.pQueueFamilyIndices = queueFamilyIndices;
        } else {
            createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }

        createInfo.preTransform = details.capabilities.currentTransform;
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        createInfo.presentMode = presentMode;
        createInfo.clipped = VK_TRUE;
        createInfo.oldSwapchain = VK_NULL_HANDLE; //used to on resize

        if (vkCreateSwapchainKHR(device,&createInfo,nullptr,&swapchain) != VK_SUCCESS) {
            std::cerr << "failed to create swapchain" << std::endl;
            exit(1);
        }

        // retrive image handles
        vkGetSwapchainImagesKHR(device,swapchain,&imageCount,nullptr);
        swapchainImages.resize(imageCount);
        vkGetSwapchainImagesKHR(device,swapchain,&imageCount,swapchainImages.data());

        swapchainImageFormat = format.format;
        swapchainExtent = extent;
    }

    SwapchainSupportDetails query_swapchain_support(VkPhysicalDevice device){
        SwapchainSupportDetails details;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device,surface,&details.capabilities);

        uint32_t formatCount;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device,surface,&formatCount,nullptr);
        if(formatCount) {
            details.formats.resize(formatCount);
            vkGetPhysicalDeviceSurfaceFormatsKHR(device,surface,&formatCount,details.formats.data());
        }

        uint32_t presentModeCount;
        vkGetPhysicalDeviceSurfacePresentModesKHR(device,surface,&presentModeCount,nullptr);
        if(presentModeCount) {
            details.presentModes.resize(presentModeCount);
            vkGetPhysicalDeviceSurfacePresentModesKHR(device,surface,&presentModeCount,details.presentModes.data());
        }
        return details;
    }

    void create_image_views() {
        swapchainImageViews.resize(swapchainImages.size());

        for(size_t i = 0; i<swapchainImages.size(); i++) {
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

            if(vkCreateImageView(device,&createInfo, nullptr,&swapchainImageViews[i]) != VK_SUCCESS){
            std::cerr << "failed to create image view" << std::endl;
            exit(1);
            }
        }
    }

    void create_render_pass() {
        // describe the color attachment
        VkAttachmentDescription colorAttachment{};
        colorAttachment.format = swapchainImageFormat;
        colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT; //no multisampling
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR; // clear after draw
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE; // store after draw
        colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        // describe the subpasses (one: just draw)
        VkAttachmentReference colorAttachmentRef{};
        colorAttachmentRef.attachment = 0; // index into attachment array
        colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &colorAttachmentRef;

        // subpass dependency (wait for swapchain to aquire the image)
        VkSubpassDependency dependency{};
       dependency.srcSubpass = VK_SUBPASS_EXTERNAL; //before this renderpass
       dependency.dstSubpass = 0;                   //out subpass
       dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
       dependency.srcAccessMask = 0;
       dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
       dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

       // assemble the render pass
       VkRenderPassCreateInfo renderPassInfo{};
       renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
       renderPassInfo.attachmentCount = 1;
       renderPassInfo.pAttachments = &colorAttachment;
       renderPassInfo.subpassCount = 1;
       renderPassInfo.pSubpasses = &subpass;
       renderPassInfo.dependencyCount = 1;
       renderPassInfo.pDependencies = &dependency;

       if(vkCreateRenderPass(device,&renderPassInfo,nullptr,&renderPass) != VK_SUCCESS) {
           std::cerr << "failed to create render pass" << std::endl;
           exit(1);
       }

    }

    // read shader file
    static std::vector<char> read_file(const std::string& filename) {
        std::ifstream file(filename,std::ios::ate | std::ios::binary);
        size_t fileSize = (size_t)file.tellg();
        std::vector<char> buffer(fileSize);
        file.seekg(0);
        file.read(buffer.data(),fileSize);
        file.close();
        return buffer;
    }

    //create shader module
    VkShaderModule create_shader_module(const std::vector<char>& code) {
        VkShaderModuleCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        info.codeSize = code.size();
        info.pCode = reinterpret_cast<const uint32_t*>(code.data());
        VkShaderModule module;
        vkCreateShaderModule(device,&info,nullptr,&module);
        return module;
    }

    // create pipeline layout
    void create_pipeline_layout() {
        VkPipelineLayoutCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        vkCreatePipelineLayout(device,&info,nullptr,&pipelineLayout);
    }
    // create graphics pipeline
    void create_graphics_pipeline() {
        auto vertCode = read_file("shaders/shader.vert.spv");
        auto fragCode = read_file("shaders/shader.frag.spv");
        VkShaderModule vertModule = create_shader_module(vertCode);
        VkShaderModule fragModule = create_shader_module(fragCode);

        VkPipelineShaderStageCreateInfo vertStage{};
        vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertStage.module = vertModule;
        vertStage.pName = "main";

        VkPipelineShaderStageCreateInfo fragStage {};
        fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragStage.module = fragModule;
        fragStage.pName = "main";

        VkPipelineShaderStageCreateInfo stages[]={vertStage,fragStage};

        VkVertexInputBindingDescription binding{};
        binding.binding = 0;
        binding.stride = sizeof(float) * 5;
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attributes[2]{};
        attributes[0].binding = 0; attributes[0].location = 0;
        attributes[0].format = VK_FORMAT_R32G32_SFLOAT; attributes[0].offset = 0;
        attributes[1].binding = 0; attributes[1].location = 1;
        attributes[1].format = VK_FORMAT_R32G32B32_SFLOAT; attributes[1].offset = 8;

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

    // create framebuffers
    void create_framebuffers(){
        swapchainFramebuffers.resize(swapchainImageViews.size());
        for(size_t i = 0 ; i < swapchainImageViews.size() ; i++){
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

    //create command pool and command buffer
    void create_command_pool() {
        QueueFamilyIndices indices = find_queue_families(physicalDevice);
        VkCommandPoolCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        info.queueFamilyIndex = indices.graphicsFamily;
        vkCreateCommandPool(device,&info,nullptr,&commandPool);
    }

    void create_command_buffer() {
        VkCommandBufferAllocateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        info.commandPool = commandPool;
        info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        info.commandBufferCount = 1;
        vkAllocateCommandBuffers(device,&info,&commandBuffer);
    }

    void record_command_buffer(uint32_t imageIndex) {
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        VkClearValue clearColor = {{{0.0f,0.0f,0.0f,1.0f}}};

        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass =renderPass;
        renderPassInfo.framebuffer = swapchainFramebuffers[imageIndex];
        renderPassInfo.renderArea.offset = {0,0};
        renderPassInfo.renderArea.extent = swapchainExtent;
        renderPassInfo.clearValueCount = 1;
        renderPassInfo.pClearValues = &clearColor;

        vkBeginCommandBuffer(commandBuffer,&beginInfo);
        vkCmdBeginRenderPass(commandBuffer,&renderPassInfo,VK_SUBPASS_CONTENTS_INLINE);
        vkCmdBindPipeline(commandBuffer,VK_PIPELINE_BIND_POINT_GRAPHICS,graphicsPipeline);
        VkBuffer vertexBuffers[] = { vertexBuffer };
        VkDeviceSize offsets[] = { 0 };
        vkCmdBindVertexBuffers(commandBuffer,0,1,vertexBuffers,offsets);
        vkCmdDraw(commandBuffer,3,1,0,0); // three vertices and one instnace
        vkCmdEndRenderPass(commandBuffer);
        vkEndCommandBuffer(commandBuffer);

    }

    // create synchronization objects
    void create_sync_objects() {
        VkSemaphoreCreateInfo semInfo{};
        semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        vkCreateSemaphore(device,&semInfo,nullptr,&imageAvailableSemaphore);
        vkCreateSemaphore(device,&semInfo,nullptr,&renderFinishedSemaphore);
        vkCreateFence(device,&fenceInfo, nullptr,&inFlightFence);
    }

    // deaw frame(called each main loop interation)
    void draw_frame() {
        vkWaitForFences(device,1,&inFlightFence,VK_TRUE,UINT64_MAX);
        vkResetFences(device,1,&inFlightFence);

        uint32_t imageIndex;
        vkAcquireNextImageKHR(device,swapchain,UINT64_MAX,imageAvailableSemaphore,VK_NULL_HANDLE,&imageIndex);
        vkResetCommandBuffer(commandBuffer,0);
        record_command_buffer(imageIndex);

        VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = &imageAvailableSemaphore;
        submitInfo.pWaitDstStageMask = waitStages;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffer;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = &renderFinishedSemaphore;

        vkQueueSubmit(graphicsQueue, 1 , &submitInfo, inFlightFence);

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = &renderFinishedSemaphore;
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = &swapchain;
        presentInfo.pImageIndices = &imageIndex;

        vkQueuePresentKHR(presentQueue,&presentInfo);
    }

    void create_vertex_buffer() {
        struct vertex { float pos[2]; float color[3]; };
        const std::vector<vertex> vertices = {
            {{-0.5f,-0.5f},{1.0f,0.0f,0.0f}},
            {{ 0.5f,-0.5f},{0.0f,1.0f,0.0f}},
            {{ 0.0f, 0.5f},{0.0f,0.0f,1.0f}},
        };
        VkDeviceSize size = sizeof(vertices[0]) * vertices.size();

        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        vkCreateBuffer(device,&bufferInfo,nullptr, &vertexBuffer);

        VkMemoryRequirements memReq;
        vkGetBufferMemoryRequirements(device,vertexBuffer,&memReq);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memReq.size;
        allocInfo.memoryTypeIndex = find_memory_type(memReq.memoryTypeBits,VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        vkAllocateMemory(device,&allocInfo,nullptr,&vertexBufferMemory);

        vkBindBufferMemory(device,vertexBuffer,vertexBufferMemory,0);

        void *data;
        vkMapMemory(device,vertexBufferMemory,0 , size,0 ,&data);
        memcpy(data,vertices.data(),(size_t)size);
        vkUnmapMemory(device,vertexBufferMemory);

    }

    uint32_t find_memory_type(uint32_t typeFilter,VkMemoryPropertyFlags properties) {
        VkPhysicalDeviceMemoryProperties memProps;
        vkGetPhysicalDeviceMemoryProperties(physicalDevice,&memProps);
        for(uint32_t i = 0; i<memProps.memoryTypeCount ; i++ ) {
            if((typeFilter & (1<<i)) && (memProps.memoryTypes[i].propertyFlags & properties) == properties )
                return i;
        }
        exit(1);
    }

    VkSurfaceFormatKHR choose_swapchain_format(const std::vector<VkSurfaceFormatKHR>& formats) {
        for(const auto& fmt : formats) {
            if(fmt.format == VK_FORMAT_B8G8R8A8_SRGB && fmt.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
                return fmt;
        }
        return formats[0]; // fallback
    }

    VkPresentModeKHR choose_swapchain_present_mode(const std::vector<VkPresentModeKHR>& modes) {
        for(const auto& mode : modes) {
            if(mode == VK_PRESENT_MODE_MAILBOX_KHR)  // triple_buffer , no tearing
                return mode;
        }
        return VK_PRESENT_MODE_FIFO_KHR; // guaranteed by spec (vsync)
    }

    VkExtent2D choose_swapchain_extent(const VkSurfaceCapabilitiesKHR& caps) {
        if(caps.currentExtent.width != UINT32_MAX)
            return caps.currentExtent;

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        VkExtent2D extent = { static_cast<uint32_t>(width), static_cast<uint32_t>(height) };
        extent.width = std::clamp(extent.width,caps.minImageExtent.width,caps.maxImageExtent.width);
        extent.height = std::clamp(extent.height, caps.minImageExtent.height,caps.maxImageExtent.height);
        return extent;
    }


};


int main(int argc, char** argv){
Triangle_drawing object;
object.run();
return 0;
}
