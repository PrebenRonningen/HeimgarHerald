// Copyright Meteor Games. All Rights Reserved.

#include "Data/DC_GameplayTags.h"

namespace DynamicCamera
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera,									"DynamicCamera",									"Dynamic Camera");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Component,							"DynamicCamera.Component",							"Dynamic Camera Components");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Component_Actor,					"DynamicCamera.Component.Actor",					"Dynamic Camera Actor Component");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Component_Controller,				"DynamicCamera.Component.Controller",				"Dynamic Camera Controller Component");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Component_GameState,				"DynamicCamera.Component.GameState",				"Dynamic Camera Game State Component");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Component_Pawn,					"DynamicCamera.Component.Pawn",						"Dynamic Camera Pawn Component");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Component_PlayerState,				"DynamicCamera.Component.PlayerState",				"Dynamic Camera Player State Component");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Controller,						"DynamicCamera.Controller",							"Dynamic Camera Controller");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Controller_CameraManager,			"DynamicCamera.Controller.CameraManager",			"Dynamic Camera Player Camera Manager Data");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Data,								"DynamicCamera.Data",								"Dynamic Camera Data");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Data_CurveTable,					"DynamicCamera.Data.CurveTable",					"Dynamic Camera CurveTable");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Data_DataTable,					"DynamicCamera.Data.DataTable",						"Dynamic Camera DataTable");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Data_DataAsset_CameraManagerData,	"DynamicCamera.Data.DataAsset.CameraManagerData",	"Dynamic Camera Camera Manager Data");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Data_DataAsset_ModifierStack,		"DynamicCamera.Data.DataAsset.ModifierStack",		"Dynamic Camera Modifier Stack Data");
	
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier,							"DynamicCamera.Modifier",							"Dynamic Camera Modifier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier_AdaptiveFrame,			"DynamicCamera.Modifier.AdaptiveFrame",				"Dynamic Camera Adaptive Frame Modifier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier_AdaptiveLead,				"DynamicCamera.Modifier.AdaptiveLead",				"Dynamic Camera Adaptive Lead Modifier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier_Boom,						"DynamicCamera.Modifier.Boom",						"Dynamic Camera Boom Modifier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier_CenterShift,				"DynamicCamera.Modifier.CenterShift",				"Dynamic Camera Center Shift Modifier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier_FOV,						"DynamicCamera.Modifier.FOV",						"Dynamic Camera Field-of-View Modifier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier_Offset,					"DynamicCamera.Modifier.Offset",					"Dynamic Camera Offset Modifier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier_Root,						"DynamicCamera.Modifier.Root",						"Dynamic Camera Root Modifier");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Modifier_UIEvasion,				"DynamicCamera.Modifier.UIEvasion",					"Dynamic Camera UI Evasion Modifier");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_PostProcess,						"DynamicCamera.PostProcess",						"Dynamic Camera PostProcess");

	UE_DEFINE_GAMEPLAY_TAG_COMMENT(DynamicCamera_Shake,								"DynamicCamera.Shake",								"Dynamic Camera Camera Shake");
}
