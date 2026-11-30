SuperStrict

Framework BRL.StandardIO
Import ESP32.Network.Hosted

Print "Hosted library: " + HostedHostVersion()
Print "Configured target: " + HostedConfiguredTarget()
Local result:Int = HostedConnect()
If result <> 0 Then RuntimeError "Hosted connection failed: " + HostedResultName(result)
Print "Hosted transport connected"

Local major:UInt, minor:UInt, patch:UInt
result = HostedFirmwareVersion(major, minor, patch)
If result = 0 Then
	Print "Companion firmware: " + major + "." + minor + "." + patch
Else
	Print "Companion firmware version unavailable"
End If

Local chip:UInt
Local target:String
result = HostedCompanionIdentity(chip, target)
If result = 0 Then
	Print "Remote identity: " + target + " (" + chip + ")"
Else
	Print "Remote identity query unavailable"
End If

result = HostedOTAPreflight()
Print "OTA preflight: " + HostedResultName(result)
If HostedOTAState() <> HostedOTAIdle Then RuntimeError "Read-only probe modified OTA state"
Local invalid:Byte[HostedOTAChunkSize]
If HostedValidateImage(invalid) = 0 Then RuntimeError "Invalid image was accepted"
If HostedOTABegin(invalid, UInt(invalid.length)) = 0 Then RuntimeError "Invalid image began OTA"
If HostedOTAWrite(invalid) = 0 Or HostedOTAFinish() = 0 Or HostedOTAActivate() = 0 Then ..
	RuntimeError "Out-of-order OTA operation was accepted"
If HostedOTAState() <> HostedOTAIdle Or HostedOTABytesWritten() <> 0 Then ..
	RuntimeError "Rejected operation changed OTA state"
Print "OTA negative checks passed"
Print "Hosted diagnostic complete"
