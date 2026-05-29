#include <iostream>
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <vulkan/vulkan_core.h>


class triangle{
    private :

        // like globle varible but for class and inside class only
        GLFWwindow* window;
        std::vector<char**> extensions;
        VkInstance instance;


        void glfw_stuff() {

            // initializes glfw , sets up glfw internal state which i dont know what are they
            std::cout<<"initializing glfw"<<std::endl;
            if(glfwInit()!=GLFW_TRUE){ // or just !glfInit() could also work
                std::cerr<<"glfwInit() failed"<<std::endl;
                exit(1);
            }

            // GLFW_CLIEN_API controls should creating window create some opengl context
            // GLFW_NO_API tell not to create opengl context since we are doing vulkan
            glfwWindowHint(GLFW_CLIENT_API,GLFW_NO_API);

            // creates a window handle by internally caling platform specific libraries
            std::cout<<"now creating a winodw handle"<<std::endl;
            window = glfwCreateWindow(800,800,"vulkan",nullptr,nullptr);
            if(!window) std::cerr<<("window creation failed")<<std::endl;

            // now getting required extensions for vulkan to work with glfw
            uint32_t glfwExtCount = 0;
            const char** glfwExts = glfwGetRequiredInstanceExtensions(&glfwExtCount);
            extensions.insert(extensions.end(),glfwExts,glfwExts+ glfwExtCount);

        }

        void vulkan_init(){

            // creating metadata for out application and it defines the version of vulkan api we target
            VkApplicationInfo appInfo{};
            appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
            appInfo.pApplicationName = "hellow triangle";
            appInfo.applicationVersion = VK_MAKE_VERSION(1,0,0);
            appInfo.pEngineName = "No Engine";
            appInfo.apiVersion = VK_API_VERSION_1_0;




        }

        void vulkan_stuff(){

        }

    public :
        void run() {
            glfw_stuff();
        }
};

int main() {

    std::cout<<"creating object of triangle class"<<std::endl;
    triangle object;
    std::cout<<"calling run method by object"<<std::endl;
    object.run();

    return 0;
}
