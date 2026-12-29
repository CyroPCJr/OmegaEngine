#pragma once

#include "D3DCommon.h"

namespace Omega::Graphics
{
	ID3D11Device* GetDevice();
	ID3D11DeviceContext* GetContext();
}