/*
    Ruby Licence
    Copyright (c) 2020-2025 Petru Soroaga petrusoroaga@yahoo.com
    All rights reserved.

    Redistribution and/or use in source and/or binary forms, with or without
    modification, are permitted provided that the following conditions are met:
        * Redistributions and/or use of the source code (partially or complete) must retain
        the above copyright notice, this list of conditions and the following disclaimer
        in the documentation and/or other materials provided with the distribution.
        * Redistributions in binary form (partially or complete) must reproduce
        the above copyright notice, this list of conditions and the following disclaimer
        in the documentation and/or other materials provided with the distribution.
        * Copyright info and developer info must be preserved as is in the user
        interface, additions could be made to that info.
        * Neither the name of the organization nor the
        names of its contributors may be used to endorse or promote products
        derived from this software without specific prior written permission.
        * Military use is not permitted.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
    ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
    WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
    DISCLAIMED. IN NO EVENT SHALL THE AUTHOR (PETRU SOROAGA) BE LIABLE FOR ANY
    DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
    (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
    LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
    ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
    (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
    SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#pragma once
#include "../base/base.h"
#include "../base/config.h"

// Ground-station-side Bluetooth audio output (A2DP sink pairing), shelled
// out to bluetoothctl the same way hardware_audio.cpp shells out to
// aplay/amixer - no direct BlueZ/dbus library linkage.

#define MAX_BLUETOOTH_AUDIO_DEVICES 16

typedef struct
{
   char szMac[18];
   char szName[64];
} bt_audio_device_t;

bool hardware_bluetooth_is_available();

// Scans for nearby discoverable devices for iScanSeconds (bounded, blocking).
// Returns the number of devices found and filled into pOutDevices (up to iMaxDevices).
int hardware_bluetooth_scan_audio_devices(bt_audio_device_t* pOutDevices, int iMaxDevices, int iScanSeconds);

bool hardware_bluetooth_pair(const char* szMac);
bool hardware_bluetooth_trust(const char* szMac);
bool hardware_bluetooth_connect(const char* szMac);
bool hardware_bluetooth_disconnect(const char* szMac);
bool hardware_bluetooth_remove(const char* szMac);
bool hardware_bluetooth_is_connected(const char* szMac);
