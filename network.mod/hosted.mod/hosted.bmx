' Copyright (c) 2026 Bruce A Henderson and contributors
' SPDX-License-Identifier: Zlib

SuperStrict

Rem
bbdoc: Manage a profile-selected ESP-Hosted wireless companion.
about: Management and OTA calls are synchronous and must run on the owner
task. OTA development is restricted to identified v2.6+ companions with
separate staging and activation; see the module README before use.
End Rem
Module ESP32.Network.Hosted
?esp32

ModuleInfo "Version: 0.1"
ModuleInfo "License: zlib/libpng"

Const HostedOTAIdle:Int = 0
Const HostedOTAWriting:Int = 1
Const HostedOTAStaged:Int = 2
Const HostedOTAFailed:Int = 3
Const HostedOTAActivated:Int = 4
Const HostedOTAChunkSize:Int = 1024
Const HostedErrorNotSupported:Int = $106

Extern "C"
	Rem
	bbdoc: Connects to the profile-selected wireless companion.
	returns: Zero on success or an ESP-IDF error.
	End Rem
	Function HostedConnect:Int() = "bmx_hosted_connect"
	Rem
	bbdoc: Returns the companion target declared by the selected board profile.
	returns: The configured target, not a live hardware identification.
	End Rem
	Function HostedConfiguredTarget:String() = "bmx_hosted_target"
	Rem
	bbdoc: Returns the linked ESP-Hosted host library version.
	returns: The host version string.
	End Rem
	Function HostedHostVersion:String() = "bmx_hosted_host_version"
	Rem
	bbdoc: Returns a descriptive ESP-IDF status code name.
	param: An ESP-IDF status code.
	returns: The corresponding error name.
	End Rem
	Function HostedResultName:String(result:Int) = "bmx_hosted_result_name"
	Rem
	bbdoc: Queries the firmware version reported by the companion.
	param: Receives the major version.
	param: Receives the minor version.
	param: Receives the patch version.
	returns: Zero on success or an ESP-IDF error.
	End Rem
	Function HostedFirmwareVersion:Int(major:UInt Var, minor:UInt Var, patch:UInt Var) = "bmx_hosted_version"
	Rem
	bbdoc: Checks whether the companion can support a staged OTA session.
	returns: Zero if supported and idle, or an ESP-IDF error.
	End Rem
	Function HostedOTAPreflight:Int() = "bmx_hosted_ota_preflight"
	Rem
	bbdoc: Finishes and stages the complete image without requesting activation.
	returns: Zero on success or an ESP-IDF error.
	End Rem
	Function HostedOTAFinish:Int() = "bmx_hosted_ota_finish"
	Rem
	bbdoc: Requests activation of the staged companion image.
	returns: Zero if acknowledged, or an ESP-IDF error.
	End Rem
	Function HostedOTAActivate:Int() = "bmx_hosted_ota_activate"
	Rem
	bbdoc: Abandons the local session without finishing or activating it.
	returns: Zero on success or an ESP-IDF error.
	End Rem
	Function HostedOTAAbandon:Int() = "bmx_hosted_ota_abandon"
	Rem
	bbdoc: Returns the local update state.
	returns: One of the HostedOTA state constants.
	End Rem
	Function HostedOTAState:Int() = "bmx_hosted_ota_state"
	Rem
	bbdoc: Returns the number of acknowledged image bytes.
	returns: The byte count.
	End Rem
	Function HostedOTABytesWritten:UInt() = "bmx_hosted_ota_written"
	Rem
	bbdoc: Returns the declared application image size.
	returns: The expected byte count.
	End Rem
	Function HostedOTAExpectedSize:UInt() = "bmx_hosted_ota_expected"
End Extern

Private
Extern "C"
	Function _Identity:Int(chip:UInt Var, target:Byte Ptr, capacity:UInt) = "bmx_hosted_identity"
	Function _Validate:Int(data:Byte Ptr, size:UInt) = "bmx_hosted_image_validate"
	Function _Begin:Int(data:Byte Ptr, size:UInt, expected:UInt) = "bmx_hosted_ota_begin"
	Function _Write:Int(data:Byte Ptr, size:UInt) = "bmx_hosted_ota_write"
End Extern
Public

Rem
bbdoc: Queries the remote-reported companion identity.
param: Receives the remote chip identifier.
param: Receives the remote target string on success.
returns: Zero on success or an ESP-IDF error; older firmware may not implement this query.
End Rem
Function HostedCompanionIdentity:Int(chip:UInt Var, target:String Var)
	Local bytes:Byte[32]
	Local result:Int = _Identity(chip, Varptr bytes[0], UInt(bytes.length))
	target = ""
	If result = 0 Then target = String.FromCString(Varptr bytes[0])
	Return result
End Function

Rem
bbdoc: Checks the first image chunk against the configured target.
param: The first application image bytes, up to HostedOTAChunkSize.
returns: Zero if the basic image header and application descriptor are valid.
End Rem
Function HostedValidateImage:Int(data:Byte[])
	If Not data Or Not data.length Then Return $104
	Return _Validate(Varptr data[0], UInt(data.length))
End Function

Rem
bbdoc: Begins a companion update using the first chunk of an application image.
param: First image chunk including the application descriptor.
param: Total unpadded application image length in bytes.
returns: Zero on success; the first chunk is transferred only after preflight.
End Rem
Function HostedOTABegin:Int(data:Byte[], expectedSize:UInt)
	If Not data Or Not data.length Then Return $104
	Return _Begin(Varptr data[0], UInt(data.length), expectedSize)
End Function

Rem
bbdoc: Sends another bounded image chunk to the companion's inactive slot.
param: Image data in sequential order, up to HostedOTAChunkSize bytes.
returns: Zero on success or an error code.
End Rem
Function HostedOTAWrite:Int(data:Byte[])
	If Not data Or Not data.length Then Return $104
	Return _Write(Varptr data[0], UInt(data.length))
End Function
?
