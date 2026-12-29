# Converts one entry point of an HLSL file. Run by omega_add_shaders with cmake -P.
#
# The shaders keep the registers of Direct3D 11, but SDL has other rules:
# - fixed descriptor sets: textures in 0 and uniforms in 1 for the vertex shader, 2 and 3 for the pixel shader
# - at most 4 uniform buffers in each stage, numbered from 0
# - TEXCOORD0, TEXCOORD1... as the only names in the vertex input, for Direct3D 12
# The first pass finds what the entry point uses, and the second one writes the files with new numbers.
# <output>.txt tells the engine how many textures there are and which register each uniform buffer had.
cmake_minimum_required(VERSION 3.25)

if(STAGE STREQUAL "vert")
	set(texture_set 0)
	set(uniform_set 1)
	set(profile vs_5_1)
else()
	set(texture_set 2)
	set(uniform_set 3)
	set(profile ps_5_1)
endif()

function(run)
	execute_process(COMMAND ${ARGN} RESULT_VARIABLE result OUTPUT_VARIABLE log ERROR_VARIABLE log)
	if(NOT result EQUAL 0)
		message(FATAL_ERROR "Failed to convert ${ENTRY} of ${SOURCE}:\n${log}")
	endif()
endfunction()

# -D reads the file as HLSL
set(compile "${GLSLANG}" --quiet -D -V -S ${STAGE} -e main --source-entrypoint ${ENTRY} -o "${OUTPUT}.spv" "${SOURCE}")

# Returns the numbers of the registers of one type that the HLSL code declares
function(find_registers type out)
	string(REGEX MATCHALL "register\\(${type}[0-9]+" matches "${hlsl}")
	list(TRANSFORM matches REPLACE ".*[a-z]" "")
	list(SORT matches COMPARE NATURAL)
	set(${out} "${matches}" PARENT_SCOPE)
endfunction()

run(${compile})
run("${SPIRV_CROSS}" "${OUTPUT}.spv" --hlsl --shader-model 51 --remove-unused-variables --output "${OUTPUT}.hlsl")
file(READ "${OUTPUT}.hlsl" hlsl)
find_registers(b uniforms)
find_registers(t textures)
find_registers(s samplers)

list(LENGTH uniforms uniform_count)
if(uniform_count GREATER 4)
	message(FATAL_ERROR "${ENTRY} of ${SOURCE} uses ${uniform_count} constant buffers, and SDL accepts 4")
endif()

# SDL binds each texture together with a sampler, so both need the same number of slots
set(texture_count 0)
foreach(slot IN LISTS textures samplers)
	if(slot GREATER_EQUAL texture_count)
		math(EXPR texture_count "${slot} + 1")
	endif()
endforeach()

set(bindings)
foreach(slot RANGE 15)
	list(APPEND bindings t${slot} ${texture_set} ${slot} s${slot} ${texture_set} ${slot})
	list(FIND uniforms ${slot} binding)
	if(binding EQUAL -1)
		math(EXPR binding "16 + ${slot}") # not used, so it must only stay out of the way
	endif()
	list(APPEND bindings b${slot} ${uniform_set} ${binding})
endforeach()

run(${compile} --resource-set-binding ${STAGE} ${bindings})
run("${SPIRV_CROSS}" "${OUTPUT}.spv" --msl --msl-version 20100 --msl-decoration-binding --remove-unused-variables --output "${OUTPUT}.msl")
if(FXC)
	run("${SPIRV_CROSS}" "${OUTPUT}.spv" --hlsl --shader-model 51 --output "${OUTPUT}.hlsl")
	run("${FXC}" /nologo /T ${profile} /E main /Fo "${OUTPUT}.dxbc" "${OUTPUT}.hlsl")
endif()
file(REMOVE "${OUTPUT}.hlsl")

list(JOIN uniforms " " uniforms)
file(WRITE "${OUTPUT}.txt" "${texture_count} ${uniforms}\n")
