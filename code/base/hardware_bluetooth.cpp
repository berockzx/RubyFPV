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

#include "base.h"
#include "config.h"
#include "hardware_bluetooth.h"
#include "hardware_procs.h"
#include <ctype.h>

bool hardware_bluetooth_is_available()
{
   char szOutput[2048];
   szOutput[0] = 0;
   hw_execute_bash_command_raw_timeout("bluetoothctl show 2>&1", szOutput, 3000);
   if ( (0 == szOutput[0]) || (NULL != strstr(szOutput, "No default controller")) )
      return false;
   if ( NULL == strstr(szOutput, "Controller") )
      return false;
   return true;
}

// Parses lines shaped like: "Device AA:BB:CC:DD:EE:FF Some Device Name"
static int _hardware_bluetooth_parse_devices_list(const char* szListOutput, bt_audio_device_t* pOutDevices, int iMaxDevices)
{
   if ( (NULL == szListOutput) || (NULL == pOutDevices) || (iMaxDevices <= 0) )
      return 0;

   char szBuffer[4096];
   strncpy(szBuffer, szListOutput, sizeof(szBuffer)-1);
   szBuffer[sizeof(szBuffer)-1] = 0;

   int iCount = 0;
   char* pszLine = strtok(szBuffer, "\n");
   while ( (NULL != pszLine) && (iCount < iMaxDevices) )
   {
      if ( 0 == strncmp(pszLine, "Device ", 7) )
      {
         char* pszMac = pszLine + 7;
         if ( strlen(pszMac) >= 17 )
         {
            strncpy(pOutDevices[iCount].szMac, pszMac, 17);
            pOutDevices[iCount].szMac[17] = 0;

            char* pszName = pszMac + 17;
            while ( (0 != *pszName) && (' ' == *pszName) )
               pszName++;
            strncpy(pOutDevices[iCount].szName, pszName, sizeof(pOutDevices[iCount].szName)-1);
            pOutDevices[iCount].szName[sizeof(pOutDevices[iCount].szName)-1] = 0;
            if ( 0 == pOutDevices[iCount].szName[0] )
               strcpy(pOutDevices[iCount].szName, "Unknown device");

            iCount++;
         }
      }
      pszLine = strtok(NULL, "\n");
   }
   return iCount;
}

int hardware_bluetooth_scan_audio_devices(bt_audio_device_t* pOutDevices, int iMaxDevices, int iScanSeconds)
{
   if ( (NULL == pOutDevices) || (iMaxDevices <= 0) )
      return 0;

   if ( iScanSeconds <= 0 )
      iScanSeconds = 8;

   log_line("[HardwareBluetooth] Starting scan for audio devices, duration: %d seconds...", iScanSeconds);

   hw_execute_bash_command_timeout("bluetoothctl power on", NULL, 3000);

   char szComm[128];
   snprintf(szComm, sizeof(szComm), "bluetoothctl --timeout %d scan on 2>&1", iScanSeconds);
   char szScanOutput[4096];
   szScanOutput[0] = 0;
   hw_execute_bash_command_raw_timeout(szComm, szScanOutput, (u32)((iScanSeconds+3)*1000));

   char szListOutput[4096];
   szListOutput[0] = 0;
   hw_execute_bash_command_raw_timeout("bluetoothctl devices 2>&1", szListOutput, 3000);

   int iCount = _hardware_bluetooth_parse_devices_list(szListOutput, pOutDevices, iMaxDevices);
   log_line("[HardwareBluetooth] Scan done. Found %d device(s).", iCount);
   return iCount;
}

bool hardware_bluetooth_pair(const char* szMac)
{
   if ( (NULL == szMac) || (0 == szMac[0]) )
      return false;

   char szComm[128];
   snprintf(szComm, sizeof(szComm), "bluetoothctl pair %s 2>&1", szMac);
   char szOutput[2048];
   szOutput[0] = 0;
   hw_execute_bash_command_raw_timeout(szComm, szOutput, 15000);
   log_line("[HardwareBluetooth] Pair result for %s: [%s]", szMac, szOutput);

   if ( (NULL != strstr(szOutput, "Failed")) )
      return false;
   // Some BlueZ versions report "org.bluez.Error.AlreadyExists" if already paired - treat as success.
   if ( (NULL != strstr(szOutput, "Pairing successful")) || (NULL != strstr(szOutput, "AlreadyExists")) )
      return true;
   return false;
}

bool hardware_bluetooth_trust(const char* szMac)
{
   if ( (NULL == szMac) || (0 == szMac[0]) )
      return false;

   char szComm[128];
   snprintf(szComm, sizeof(szComm), "bluetoothctl trust %s 2>&1", szMac);
   char szOutput[2048];
   szOutput[0] = 0;
   hw_execute_bash_command_raw_timeout(szComm, szOutput, 5000);
   log_line("[HardwareBluetooth] Trust result for %s: [%s]", szMac, szOutput);
   return (NULL == strstr(szOutput, "Failed"));
}

bool hardware_bluetooth_connect(const char* szMac)
{
   if ( (NULL == szMac) || (0 == szMac[0]) )
      return false;

   char szComm[128];
   snprintf(szComm, sizeof(szComm), "bluetoothctl connect %s 2>&1", szMac);
   char szOutput[2048];
   szOutput[0] = 0;
   hw_execute_bash_command_raw_timeout(szComm, szOutput, 15000);
   log_line("[HardwareBluetooth] Connect result for %s: [%s]", szMac, szOutput);

   if ( NULL != strstr(szOutput, "Failed") )
      return false;
   if ( (NULL != strstr(szOutput, "Connection successful")) || (NULL != strstr(szOutput, "already connected")) )
      return true;
   return false;
}

bool hardware_bluetooth_disconnect(const char* szMac)
{
   if ( (NULL == szMac) || (0 == szMac[0]) )
      return false;

   char szComm[128];
   snprintf(szComm, sizeof(szComm), "bluetoothctl disconnect %s 2>&1", szMac);
   char szOutput[2048];
   szOutput[0] = 0;
   hw_execute_bash_command_raw_timeout(szComm, szOutput, 8000);
   log_line("[HardwareBluetooth] Disconnect result for %s: [%s]", szMac, szOutput);
   return (NULL == strstr(szOutput, "Failed"));
}

bool hardware_bluetooth_remove(const char* szMac)
{
   if ( (NULL == szMac) || (0 == szMac[0]) )
      return false;

   char szComm[128];
   snprintf(szComm, sizeof(szComm), "bluetoothctl remove %s 2>&1", szMac);
   char szOutput[2048];
   szOutput[0] = 0;
   hw_execute_bash_command_raw_timeout(szComm, szOutput, 5000);
   log_line("[HardwareBluetooth] Remove result for %s: [%s]", szMac, szOutput);
   return true;
}

bool hardware_bluetooth_is_connected(const char* szMac)
{
   if ( (NULL == szMac) || (0 == szMac[0]) )
      return false;

   char szComm[128];
   snprintf(szComm, sizeof(szComm), "bluetoothctl info %s 2>&1", szMac);
   char szOutput[2048];
   szOutput[0] = 0;
   hw_execute_bash_command_raw_timeout(szComm, szOutput, 5000);
   return (NULL != strstr(szOutput, "Connected: yes"));
}
