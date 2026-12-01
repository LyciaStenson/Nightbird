#include "Vulkan/Sync.h"

#include "Vulkan/Config.h"

#include "Core/Log.h"

namespace Nightbird::Vulkan
{
	Sync::Sync(VkDevice logicalDevice)
		: m_LogicalDevice(logicalDevice)
	{
		CreateSyncObjects();
	}

	Sync::~Sync()
	{
		CleanupSyncObjects();
	}

	void Sync::CreateSyncObjects()
	{
		m_ImageAvailableSemaphores.resize(Config::MAX_FRAMES_IN_FLIGHT);
		m_InFlightFences.resize(Config::MAX_FRAMES_IN_FLIGHT);

		VkSemaphoreCreateInfo semaphoreInfo{};
		semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		VkFenceCreateInfo fenceInfo{};
		fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		for (size_t i = 0; i < Config::MAX_FRAMES_IN_FLIGHT; i++)
		{
			if (vkCreateSemaphore(m_LogicalDevice, &semaphoreInfo, nullptr, &m_ImageAvailableSemaphores[i]) != VK_SUCCESS ||
				vkCreateFence(m_LogicalDevice, &fenceInfo, nullptr, &m_InFlightFences[i]) != VK_SUCCESS)
			{
				Core::Log::Error("Vulkan::Sync: Failed to create semaphores and fence");
				return;
			}
		}
	}

	void Sync::CreateRenderFinishedSemaphores(uint32_t imageCount)
	{
		DestroyRenderFinishedSemaphores();
		m_RenderFinishedSemaphores.resize(imageCount);

		VkSemaphoreCreateInfo semaphoreInfo{};
		semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		for (uint32_t i = 0; i < imageCount; i++)
		{
			if (vkCreateSemaphore(m_LogicalDevice, &semaphoreInfo, nullptr, &m_RenderFinishedSemaphores[i]) != VK_SUCCESS)
			{
				Core::Log::Error("Vulkan::Sync: Failed to create render finished semaphore");
				return;
			}
		}
	}

	void Sync::DestroyRenderFinishedSemaphores()
	{
		for (VkSemaphore semaphore : m_RenderFinishedSemaphores)
			vkDestroySemaphore(m_LogicalDevice, semaphore, nullptr);
		m_RenderFinishedSemaphores.clear();
	}

	void Sync::CleanupSyncObjects()
	{
		for (size_t i = 0; i < m_ImageAvailableSemaphores.size(); i++)
		{
			vkDestroySemaphore(m_LogicalDevice, m_ImageAvailableSemaphores[i], nullptr);
			vkDestroyFence(m_LogicalDevice, m_InFlightFences[i], nullptr);
		}

		m_ImageAvailableSemaphores.clear();
		m_InFlightFences.clear();

		DestroyRenderFinishedSemaphores();
	}
}
