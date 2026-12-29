#include "Precompiled.h"
#include "BlockAllocator.h"
#include "DebugUtil.h"

#include <numeric>

using namespace Omega;
using namespace Omega::Core;

BlockAllocator::BlockAllocator(size_t blockSize, size_t capacity)
	: mData(nullptr)
	, mBlockSize(blockSize)
	, mCapacity(capacity)
{
	OMEGAASSERT(capacity > 0u, "Invalid capacity.");
	mFreeSlots.resize(capacity);
	mData = malloc(blockSize * capacity);
	std::iota(mFreeSlots.begin(), mFreeSlots.end(), size_t{ 0 });
}

BlockAllocator::~BlockAllocator()
{
	mFreeSlots.clear();
	free(mData);
}

void* BlockAllocator::Allocate() noexcept
{
	if (mFreeSlots.empty()) return nullptr;
	const size_t key = mFreeSlots.back();
	mFreeSlots.pop_back();
	return static_cast<uint8_t*>(mData) + key * mBlockSize;
}

void BlockAllocator::Free(void* ptr)
{
	if (!ptr) return;

	const auto offset = static_cast<size_t>(static_cast<uint8_t*>(ptr) - static_cast<uint8_t*>(mData));
	OMEGAASSERT(offset < mBlockSize * mCapacity && offset % mBlockSize == 0, "Pointer was not allocated by this allocator.");
	mFreeSlots.push_back(offset / mBlockSize);
}
