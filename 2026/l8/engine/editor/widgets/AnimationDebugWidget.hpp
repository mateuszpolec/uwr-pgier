#if defined(DEBUG)
#pragma once

#include <string>

#include "engine/editor/widgets/Widget.hpp"

namespace engine::editor
{
	class CAnimationDebugWidget : public IWidget
	{
	public:
		CAnimationDebugWidget() = default;
		~CAnimationDebugWidget() = default;

		[[nodiscard]] std::string_view GetName() const override { return "Animation Debug"; }
		[[nodiscard]] std::string_view GetMenuName() const override { return "Debug"; }

		void Frame(float _dt) override {}
		void Render() override;

		[[nodiscard]] bool GetRenderInMenu() const override { return true; }

	private:

		std::string m_Filter;
		bool m_OnlyPlaying{ false };
	};
}
#endif