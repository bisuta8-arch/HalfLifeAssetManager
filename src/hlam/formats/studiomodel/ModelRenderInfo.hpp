#pragma once

#include <array>
#include <cstdint>

#include <QString>

#include <glm/vec3.hpp>

#include "formats/studiomodel/StudioModelFileFormat.hpp"

/**
*	@ingroup StudioModelRenderer
*
*	@{
*/

namespace studiomdl
{
class EditableStudioModel;

/**
*	Data structure used to pass model render info into the engine.
*	TODO: this should only explicitly declare variables for studiomodel specific settings. Common settings should be accessed through a shared interface.
*/
struct ModelRenderInfo
{
	glm::vec3 Origin;
	glm::vec3 Angles;
	glm::vec3 Scale;

	EditableStudioModel* Model;

	bool PBRPreview = false;
	float PBRRoughness = 0.55f;
	float PBRMetallic = 0.0f;
	bool PBRDoubleSided = false;
	bool PBRAlphaTest = false;
	bool PBRUseAlbedoMap = false;
	bool PBRUseRoughnessMap = false;
	bool PBRUseMetallicMap = false;
	bool PBRUseAmbientOcclusion = false;
	bool PBRUseEmission = false;
	QString PBRAlbedoMap;
	QString PBRRoughnessMap;
	QString PBRMetallicMap;
	QString PBRAmbientOcclusionMap;
	QString PBR emissionMap;

	float Transparency;

	int Sequence;
	float Frame;
	int Bodygroup;
	int Skin;

	std::array<std::uint8_t, SequenceBlendCount> Blender;

	std::array<std::uint8_t, ControllerCount> Controller;
	std::uint8_t Mouth;
};
}

/** @} */
