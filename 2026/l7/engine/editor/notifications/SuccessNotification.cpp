#if defined(DEBUG)

#include <algorithm>
#include <imgui/imgui_internal.h>

#include "SuccessNotification.hpp"


namespace engine::editor::notifications
{
	CSuccessNotification::CSuccessNotification(CNotificationsManager& _manager)
		: INotification(_manager)
	{

	}

	void CSuccessNotification::Render()
	{
		if (!m_Active)
		{
			return;
		}

		const float alpha = std::clamp(1.f - (m_DisplayTime / MAX_DISPLAY_TIME), MIN_ALPHA, 1.f);

		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.15f, 0.15f, 0.15f, alpha));
		ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.16f, 0.62f, 0.28f, alpha));

		ImGui::SetNextWindowPos(m_Position);

		if (ImGui::Begin("Success Notification", &m_Active, DEFAULT_FLAGS))
		{
			ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
			ImGui::TextUnformatted(m_Message.c_str());
		}

		ImGui::End();
		ImGui::PopStyleColor(2);
	}
}
#endif