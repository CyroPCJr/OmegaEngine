#pragma once

#include "Common.h"

namespace Omega::Graphics
{
	class RasterizerState final
	{
	public:
		enum class CullMode { Front, Back, None };
		enum class FillMode { Solid, Wireframe };

		RasterizerState() = default;
		~RasterizerState() = default;

		RasterizerState(const RasterizerState&) = delete;
		RasterizerState& operator=(const RasterizerState&) = delete;

		void Initialize(CullMode cullMode, FillMode fillMode);
		void Terminate();

		void Set();
		void Clear();

	private:
		CullMode mCullMode = CullMode::Back;
		FillMode mFillMode = FillMode::Solid;
	};
}