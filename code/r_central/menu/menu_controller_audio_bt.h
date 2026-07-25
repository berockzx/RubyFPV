#pragma once
#include "menu_objects.h"
#include "../../base/hardware_bluetooth.h"

class MenuControllerAudioBluetooth: public Menu
{
   public:
      MenuControllerAudioBluetooth();
      virtual ~MenuControllerAudioBluetooth();
      virtual void onShow();
      virtual void onSelectItem();

   private:
      void addItems();
      void _doScan();
      void _pairAndConnect(int iFoundDeviceIndex);
      void _forget();

      int m_IndexScan;
      int m_IndexForget;
      int m_IndexDevices[MAX_BLUETOOTH_AUDIO_DEVICES];
      int m_iDevicesCount;
      bt_audio_device_t m_FoundDevices[MAX_BLUETOOTH_AUDIO_DEVICES];
};
