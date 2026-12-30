#pragma once

#include "AnimationClip.h"

namespace Omega::Graphics
{
	class AnimationIO
	{
	public:
		static void Write(FILE* file, const Animation& animation);
		[[nodiscard]] static bool Read(FILE* file, Animation& animation);

		static void Write(FILE* file, const AnimationClip& animationClip);
		[[nodiscard]] static bool Read(FILE* file, AnimationClip& animationClip);
	};
}