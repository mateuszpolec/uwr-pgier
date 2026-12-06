#if defined(DEBUG)
#include <imgui/imgui.h>
#include <imgui/misc/cpp/imgui_stdlib.h>

#include "AnimationDebugWidget.hpp"

#include "engine/game/Game.hpp"
#include "engine/ecs/components/Component_Animatable.hpp"
#include "engine/ecs/components/Component_Tags.hpp"

namespace engine::editor
{
	namespace
	{
		const char* GetPlaybackState(const engine::ecs::components::SCoAnimatable& _animatable)
		{
			if (_animatable.IsFinished())
			{
				return "Finished";
			}
			return _animatable.IsPlaying() ? "Playing" : "Paused";
		}

		ImVec4 GetPlaybackStateColor(const engine::ecs::components::SCoAnimatable& _animatable)
		{
			if (_animatable.IsFinished())
			{
				return { 0.6f, 0.6f, 0.6f, 1.f };
			}
			return _animatable.IsPlaying() ? ImVec4{ 0.3f, 1.f, 0.3f, 1.f } : ImVec4{ 1.f, 0.8f, 0.2f, 1.f };
		}

		std::string JoinTags(const engine::ecs::components::SCoTags* _tags)
		{
			std::string result;
			if (!_tags)
			{
				return result;
			}

			for (const auto& tag : _tags->Values)
			{
				if (!result.empty())
				{
					result += ", ";
				}
				result += tag;
			}
			return result;
		}
	}

	void CAnimationDebugWidget::Render()
	{
		using namespace engine::ecs::components;

		if (ImGui::Begin(GetName().data(), &m_Visible))
		{
			auto& entity_manager = engine::game::CGame::Get().GetEntityManager();
			const auto& animation_manager = engine::game::CGame::Get().GetAnimationManager();

			size_t total_count = 0;
			size_t playing_count = 0;
			entity_manager.ForEach<SCoAnimatable>(
				[&](engine::ecs::entity_id_t, const SCoAnimatable& _animatable)
				{
					++total_count;
					if (_animatable.IsPlaying())
					{
						++playing_count;
					}
				});

			ImGui::Text("Loaded animations: %zu", animation_manager.GetAnimationCount());
			ImGui::Text("Animatable entities: %zu (playing: %zu)", total_count, playing_count);
			ImGui::Separator();

			ImGui::SetNextItemWidth(200.f);
			ImGui::InputTextWithHint("##Filter", "Filter animation/sequence...", &m_Filter);
			ImGui::SameLine();
			ImGui::Checkbox("Only playing", &m_OnlyPlaying);

			constexpr ImGuiTableFlags table_flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;

			if (ImGui::BeginTable("AnimatableEntities", 7, table_flags))
			{
				ImGui::TableSetupScrollFreeze(0, 1);
				ImGui::TableSetupColumn("Entity", ImGuiTableColumnFlags_WidthFixed, 60.f);
				ImGui::TableSetupColumn("Tags");
				ImGui::TableSetupColumn("Animation");
				ImGui::TableSetupColumn("Sequence");
				ImGui::TableSetupColumn("Frame", ImGuiTableColumnFlags_WidthFixed, 50.f);
				ImGui::TableSetupColumn("State", ImGuiTableColumnFlags_WidthFixed, 70.f);
				ImGui::TableSetupColumn("Speed", ImGuiTableColumnFlags_WidthFixed, 50.f);
				ImGui::TableHeadersRow();

				entity_manager.ForEach<SCoAnimatable>(
					[&](engine::ecs::entity_id_t _entity_id, const SCoAnimatable& _animatable)
					{
						if (m_OnlyPlaying && !_animatable.IsPlaying())
						{
							return;
						}

						if (!m_Filter.empty()
							&& _animatable.ActiveAnimation.find(m_Filter) == std::string::npos
							&& _animatable.ActiveSequence.find(m_Filter) == std::string::npos
							&& _animatable.Animation.find(m_Filter) == std::string::npos
							&& _animatable.Sequence.find(m_Filter) == std::string::npos)
						{
							return;
						}

						const bool pending_change = _animatable.ActiveAnimation != _animatable.Animation || _animatable.ActiveSequence != _animatable.Sequence;

						ImGui::TableNextRow();

						ImGui::TableNextColumn();
						ImGui::Text("%llu", static_cast<unsigned long long>(_entity_id));

						ImGui::TableNextColumn();
						ImGui::TextUnformatted(JoinTags(entity_manager.FindComponent<SCoTags>(_entity_id)).c_str());

						ImGui::TableNextColumn();
						ImGui::TextUnformatted(_animatable.ActiveAnimation.empty() ? "-" : _animatable.ActiveAnimation.c_str());
						if (pending_change && ImGui::IsItemHovered())
						{
							ImGui::SetTooltip("Requested: %s / %s", _animatable.Animation.c_str(), _animatable.Sequence.c_str());
						}

						ImGui::TableNextColumn();
						ImGui::TextUnformatted(_animatable.ActiveSequence.empty() ? "-" : _animatable.ActiveSequence.c_str());

						ImGui::TableNextColumn();
						ImGui::Text("%d", _animatable.Playback.GetFrameIndex());

						ImGui::TableNextColumn();
						ImGui::TextColored(GetPlaybackStateColor(_animatable), "%s", GetPlaybackState(_animatable));

						ImGui::TableNextColumn();
						ImGui::Text("%.2f", _animatable.SpeedMultiplier);
					});

				ImGui::EndTable();
			}
		}
		ImGui::End();
	}
}
#endif