#include <iostream>
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <vulkan/vulkan_core.h>
#include <cstring>
#include <cstdlib>

#ifdef NDBUG
#define enableLayer = false;
#else
#define enableLayer = true;
#endif

class triangle{
    private :

        // like globle varible but for class and inside class only
        GLFWwindow* window;
        VkInstance instance;



        void glfw_stuff() {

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
        }

        void vulkan_init(){

            // creating metadata for out application and it defines the version of vulkan api we target
            VkApplicationInfo appInfo{};
            appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
            appInfo.pApplicationName = "hellow triangle";
            appInfo.applicationVersion = VK_MAKE_VERSION(1,0,0);
            appInfo.pEngineName = "No Engine";
            appInfo.apiVersion = VK_API_VERSION_1_3;

            // create data to help create a v ulkan instance , it bundles app info, layers and instance extension to enable
            VkInstanceCreateInfo createInfo{};
            createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
            createInfo.pApplicationInfo = &appInfo;

            // vector to store extensions and validationLayers so its easier to handle
            std::vector<const char*> extensions;
            std::vector<const char*> validationLayers = {(char*)"VK_LAYER_KHRONOS_validation"};

            // now getting required extensions for vulkan to work with glfw
            uint32_t glfwExtCount = 0;
            const char** glfwExts = glfwGetRequiredInstanceExtensions(&glfwExtCount);
            extensions.insert(extensions.end(),glfwExts,glfwExts+ glfwExtCount);

            // adding these extensions so our instance get access to them
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
            extensions.push_back(VK_KHR_SURFACE_EXTENSION_NAME);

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

            createInfo.enabledExtensionCount = (uint32_t) extensions.size();
            createInfo.ppEnabledExtensionNames = extensions.data();
            createInfo.enabledLayerCount = (uint32_t) validationLayers.size();
            createInfo.ppEnabledLayerNames = validationLayers.data();

            //now adding a debug callback

            // now creating a instance/handle, load the drivers with provided layers/extensions
            if(vkCreateInstance(&createInfo,nullptr,&instance) != VK_SUCCESS) {
                std::cerr<<"failed to create instance"<<std::endl;
            }


        }

        void vulkan_stuff(){

        }



        void cleanup() {


            vkDestroyInstance(instance,nullptr);
            glfwDestroyWindow(window);
            glfwTerminate();
        }

    public :
        void run() {
            glfw_stuff();
            vulkan_init();
            vulkan_stuff();


            cleanup();
        }
};

int main() {

    std::cout<<"creating object of triangle class"<<std::endl;
    triangle object;
    std::cout<<"calling run method by object"<<std::endl;
    object.run();

    return 0;
}
