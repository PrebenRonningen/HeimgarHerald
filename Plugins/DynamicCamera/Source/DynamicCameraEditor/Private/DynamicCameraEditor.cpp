// Copyright Meteor Games. All Rights Reserved.

#include "DynamicCameraEditor.h"

#define LOCTEXT_NAMESPACE "FDynamicCameraEditorModule"

void FDynamicCameraEditorModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FDynamicCameraEditorModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FDynamicCameraEditorModule, DynamicCameraEditor)