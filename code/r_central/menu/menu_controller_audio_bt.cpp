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

#include "menu.h"
#include "menu_controller_audio_bt.h"
#include "menu_item_section.h"
#include "menu_item_text.h"
#include "../../base/hardware_bluetooth.h"
#include "../../base/ctrl_settings.h"

MenuControllerAudioBluetooth::MenuControllerAudioBluetooth(void)
:Menu(MENU_ID_CONTROLLER_AUDIO_BLUETOOTH, L("Bluetooth Audio Output"), NULL)
{
   m_Width = 0.34;
   m_xPos = menu_get_XStartPos(m_Width); m_yPos = 0.22;
   m_iDevicesCount = 0;
   addItems();
}

MenuControllerAudioBluetooth::~MenuControllerAudioBluetooth()
{
}

void MenuControllerAudioBluetooth::onShow()
{
   int iTmp = getSelectedMenuItemIndex();
   addItems();
   Menu::onShow();
   if ( iTmp >= 0 )
      m_SelectedIndex = iTmp;
   if ( m_SelectedIndex >= m_ItemsCount )
      m_SelectedIndex = m_ItemsCount-1;
}

void MenuControllerAudioBluetooth::addItems()
{
   removeAllItems();

   m_IndexScan = -1;
   m_IndexForget = -1;
   for( int i=0; i<MAX_BLUETOOTH_AUDIO_DEVICES; i++ )
      m_IndexDevices[i] = -1;

   ControllerSettings* pCS = get_ControllerSettings();

   if ( ! hardware_bluetooth_is_available() )
   {
      addMenuItem(new MenuItemText(L("No Bluetooth adapter was detected on this controller.")));
      return;
   }

   addMenuItem(new MenuItemSection(L("Current Output Device")));
   if ( (NULL != pCS) && pCS->iAudioOutputUseBluetooth && (0 != pCS->szAudioOutputBTMac[0]) )
   {
      char szBuff[160];
      bool bConnected = hardware_bluetooth_is_connected(pCS->szAudioOutputBTMac);
      snprintf(szBuff, sizeof(szBuff), "%s (%s) - %s", pCS->szAudioOutputBTName, pCS->szAudioOutputBTMac, bConnected?L("connected"):L("not connected"));
      addMenuItem(new MenuItemText(szBuff));
      m_IndexForget = addMenuItem(new MenuItem(L("Forget / Disable Bluetooth Output"), L("Removes the paired device and switches back to the local audio output.")));
   }
   else
      addMenuItem(new MenuItemText(L("No Bluetooth device configured. Audio is played on the local output.")));

   addMenuItem(new MenuItemSection(L("Pair a New Device")));
   m_IndexScan = addMenuItem(new MenuItem(L("Scan for devices"), L("Scans for nearby discoverable Bluetooth audio devices (about 8 seconds).")));

   if ( 0 == m_iDevicesCount )
      addMenuItem(new MenuItemText(L("No devices found yet. Put your headset/speaker in pairing mode and scan.")));
   else
   {
      for( int i=0; i<m_iDevicesCount; i++ )
      {
         char szBuff[128];
         snprintf(szBuff, sizeof(szBuff), "%s (%s)", m_FoundDevices[i].szName, m_FoundDevices[i].szMac);
         m_IndexDevices[i] = addMenuItem(new MenuItem(szBuff, L("Pair, trust and connect to this device for audio output.")));
      }
   }
}

void MenuControllerAudioBluetooth::_doScan()
{
   log_line("[MenuControllerAudioBluetooth] Starting Bluetooth scan...");
   addMessage(L("Scanning for Bluetooth devices, please wait..."));
   m_iDevicesCount = hardware_bluetooth_scan_audio_devices(m_FoundDevices, MAX_BLUETOOTH_AUDIO_DEVICES, 8);
   if ( 0 == m_iDevicesCount )
      addMessage(L("No Bluetooth devices found. Make sure your headset/speaker is in pairing mode and try again."));
   else
      addMessage(L("Scan complete."));
   addItems();
   invalidate();
}

void MenuControllerAudioBluetooth::_pairAndConnect(int iFoundDeviceIndex)
{
   if ( (iFoundDeviceIndex < 0) || (iFoundDeviceIndex >= m_iDevicesCount) )
      return;

   bt_audio_device_t* pDevice = &(m_FoundDevices[iFoundDeviceIndex]);
   log_line("[MenuControllerAudioBluetooth] Pairing with %s (%s)...", pDevice->szName, pDevice->szMac);
   addMessage(L("Pairing, please wait..."));

   bool bOk = hardware_bluetooth_pair(pDevice->szMac);
   if ( bOk )
      bOk = hardware_bluetooth_trust(pDevice->szMac);
   if ( bOk )
      bOk = hardware_bluetooth_connect(pDevice->szMac);

   if ( bOk )
   {
      ControllerSettings* pCS = get_ControllerSettings();
      if ( NULL != pCS )
      {
         strncpy(pCS->szAudioOutputBTMac, pDevice->szMac, sizeof(pCS->szAudioOutputBTMac)-1);
         pCS->szAudioOutputBTMac[sizeof(pCS->szAudioOutputBTMac)-1] = 0;
         strncpy(pCS->szAudioOutputBTName, pDevice->szName, sizeof(pCS->szAudioOutputBTName)-1);
         pCS->szAudioOutputBTName[sizeof(pCS->szAudioOutputBTName)-1] = 0;
         pCS->iAudioOutputUseBluetooth = 1;
         save_ControllerSettings();
      }
      addMessage(L("Bluetooth audio device paired and connected."));
   }
   else
      addMessage(L("Failed to pair/connect to the selected Bluetooth device."));

   addItems();
   invalidate();
}

void MenuControllerAudioBluetooth::_forget()
{
   ControllerSettings* pCS = get_ControllerSettings();
   if ( NULL == pCS )
      return;

   if ( 0 != pCS->szAudioOutputBTMac[0] )
   {
      hardware_bluetooth_disconnect(pCS->szAudioOutputBTMac);
      hardware_bluetooth_remove(pCS->szAudioOutputBTMac);
   }
   pCS->iAudioOutputUseBluetooth = 0;
   pCS->szAudioOutputBTMac[0] = 0;
   pCS->szAudioOutputBTName[0] = 0;
   save_ControllerSettings();

   addMessage(L("Bluetooth output disabled. Audio switched back to the local output."));
   addItems();
   invalidate();
}

void MenuControllerAudioBluetooth::onSelectItem()
{
   Menu::onSelectItem();
   if ( (-1 == m_SelectedIndex) || (m_pMenuItems[m_SelectedIndex]->isEditing()) )
      return;

   if ( (m_IndexScan != -1) && (m_SelectedIndex == m_IndexScan) )
   {
      _doScan();
      return;
   }

   if ( (m_IndexForget != -1) && (m_SelectedIndex == m_IndexForget) )
   {
      _forget();
      return;
   }

   for( int i=0; i<m_iDevicesCount; i++ )
   {
      if ( (m_IndexDevices[i] != -1) && (m_SelectedIndex == m_IndexDevices[i]) )
      {
         _pairAndConnect(i);
         return;
      }
   }
}
