#include <vulkan/vulkan.h>
#include <stdio.h>

int main(void) {
    uint32_t version = 0, count = 0;
    VkInstance instance;
    VkInstanceCreateInfo info = {.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    if (vkEnumerateInstanceVersion(&version) != VK_SUCCESS ||
        version != VK_MAKE_API_VERSION(0, 1, 4, 372)) return 1;
    if (vkCreateInstance(&info, NULL, &instance) != VK_SUCCESS) return 2;
    VkResult status = vkEnumeratePhysicalDevices(instance, &count, NULL);
    vkDestroyInstance(instance, NULL);
    printf("%zu-bit Vulkan loader 1.4.372, %u devices\n", sizeof(void *) * 8, count);
    return status == VK_SUCCESS && count ? 0 : 3;
}
