# Converts the HLSL shaders while the project is built, for the graphics API of each system:
# SPIR-V for Vulkan, MSL for Metal and DXBC for Direct3D 12.
find_program(GLSLANG_EXECUTABLE NAMES glslang glslangValidator REQUIRED)
find_program(SPIRV_CROSS_EXECUTABLE NAMES spirv-cross REQUIRED)
if(WIN32)
	# Part of the Windows SDK, in the PATH that conanbuild.bat sets
	find_program(FXC_EXECUTABLE NAMES fxc REQUIRED)
endif()

# omega_add_shaders(<target> <file.fx>...)
# Each file needs the entry points VS and PS. SDL expects the resources of each stage in
# fixed register spaces, which the shaders receive as TEXTURE_SPACE and UNIFORM_SPACE.
function(omega_add_shaders target)
	set(output_dir "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/Shaders")
	set(outputs)

	foreach(source IN LISTS ARGN)
		get_filename_component(source "${source}" ABSOLUTE)
		get_filename_component(name "${source}" NAME_WE)

		foreach(stage vert frag)
			if(stage STREQUAL "vert")
				set(entry VS)
				set(profile vs_5_1)
				set(defines -DTEXTURE_SPACE=space0 -DUNIFORM_SPACE=space1)
			else()
				set(entry PS)
				set(profile ps_5_1)
				set(defines -DTEXTURE_SPACE=space2 -DUNIFORM_SPACE=space3)
			endif()

			set(output "${output_dir}/${name}.${stage}")
			set(stage_outputs "${output}.spv" "${output}.msl")
			set(dxbc_command)
			if(WIN32)
				list(APPEND stage_outputs "${output}.dxbc")
				string(REPLACE "-D" "/D" fxc_defines "${defines}")
				set(dxbc_command COMMAND "${FXC_EXECUTABLE}" /nologo /T ${profile} /E ${entry} ${fxc_defines} /Fo "${output}.dxbc" "${source}")
			endif()

			add_custom_command(
				OUTPUT ${stage_outputs}
				COMMAND "${CMAKE_COMMAND}" -E make_directory "${output_dir}"
				# -D reads the file as HLSL
				COMMAND "${GLSLANG_EXECUTABLE}" --quiet -D -V -S ${stage} -e main --source-entrypoint ${entry} ${defines} -o "${output}.spv" "${source}"
				COMMAND "${SPIRV_CROSS_EXECUTABLE}" "${output}.spv" --msl --msl-version 20100 --msl-decoration-binding --remove-unused-variables --output "${output}.msl"
				${dxbc_command}
				DEPENDS "${source}"
				COMMENT "Converting shader ${name}.${stage}"
				VERBATIM
			)
			list(APPEND outputs ${stage_outputs})
		endforeach()
	endforeach()

	add_custom_target(${target} DEPENDS ${outputs})
endfunction()
