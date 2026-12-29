# Converts the HLSL shaders while the project is built, for the graphics API of each system:
# SPIR-V for Vulkan, MSL for Metal and DXBC for Direct3D 12.
find_program(GLSLANG_EXECUTABLE NAMES glslang glslangValidator REQUIRED)
find_program(SPIRV_CROSS_EXECUTABLE NAMES spirv-cross REQUIRED)
if(WIN32)
	# Part of the Windows SDK, in the PATH that conanbuild.bat sets
	find_program(FXC_EXECUTABLE NAMES fxc REQUIRED)
endif()

# omega_add_shaders(<target> <file.fx>...)
# Converts every function whose name starts with VS (vertex shader) or PS (pixel shader).
# PSGreyScale of PostProcessing.fx becomes Shaders/PostProcessing.PSGreyScale.* next to the executables.
function(omega_add_shaders target)
	set(script "${PROJECT_SOURCE_DIR}/cmake/ConvertShader.cmake")
	set(output_dir "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Shaders")
	set(outputs)

	foreach(source IN LISTS ARGN)
		get_filename_component(source "${source}" ABSOLUTE)
		get_filename_component(name "${source}" NAME_WE)

		set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${source}")
		file(STRINGS "${source}" entries REGEX "^[A-Za-z0-9_]+ (VS|PS)[A-Za-z]*\\(")
		list(TRANSFORM entries REPLACE "^[A-Za-z0-9_]+ ([A-Za-z]+)\\(.*" "\\1")

		foreach(entry IN LISTS entries)
			if(entry MATCHES "^VS")
				set(stage vert)
			else()
				set(stage frag)
			endif()

			set(output "${output_dir}/${name}.${entry}")
			set(entry_outputs "${output}.txt" "${output}.spv" "${output}.msl")
			set(fxc_argument)
			if(WIN32)
				list(APPEND entry_outputs "${output}.dxbc")
				set(fxc_argument "-DFXC=${FXC_EXECUTABLE}")
			endif()

			add_custom_command(
				OUTPUT ${entry_outputs}
				COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_dir}"
				COMMAND "${CMAKE_COMMAND}"
					"-DSOURCE=${source}" -DENTRY=${entry} -DSTAGE=${stage} "-DOUTPUT=${output}"
					"-DGLSLANG=${GLSLANG_EXECUTABLE}" "-DSPIRV_CROSS=${SPIRV_CROSS_EXECUTABLE}" ${fxc_argument}
					-P "${script}"
				DEPENDS "${source}" "${script}"
				COMMENT "Converting shader ${name}.${entry}"
				VERBATIM
			)
			list(APPEND outputs ${entry_outputs})
		endforeach()
	endforeach()

	add_custom_target(${target} DEPENDS ${outputs})
endfunction()
