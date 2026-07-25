#pragma once

#include "../base/base.h"
#include "../base/config.h"
#include "../base/models.h"
#include "../radio/radiopackets2.h"
#include "generic_tx_ecbuffers.h"

class ProcessorTxAudio
{
   public:
      ProcessorTxAudio();
      virtual ~ProcessorTxAudio();

      void init(Model* pModel);
      void resetState(Model* pModel);
      u32 getAverageAudioInputBps();

      int openAudioStream();
      void closeAudioStream();

      int startLocalRecording();
      int stopLocalRecording();
      
      int tryReadAudioInputStream();
      int getPendingAudioPackets();
      void sendAudioPackets();

   protected:
      void _localRecordBuffer(u8* pBuffer, int iLength);
      void _sendAudioPacket(u8* pBuffer, int iLength, u32 uAudioPacketIndex);
      void _openRecordingFile();
      void _closeRecordingFile();
      void _writeRecordingSamples(u8* pBuffer, int iLength);
      void _writeWavHeaderPlaceholder(FILE* fd);
      void _patchWavHeaderSizes(FILE* fd, u32 uDataBytesWritten);

      GenericTxECBuffers* m_pBuffers;
      int m_iAudioStream;
      FILE* m_fAudioRecordingFile;
      bool m_bLocalRecording;
      int m_iRecordingFileNumber;
      u32 m_uRecordingBytesWritten;
      int m_iRecordingSampleRate;
      int m_iRecordingBitsPerSample;
      int m_iRecordingChannels;
      bool m_bRecordingSourceIsBigEndian;
      int m_iSchemePacketSize;
      int m_iSchemeDataPackets;
      int m_iSchemeECPackets;

      u32 m_uTimeLastTryReadAudioInputStream;

      int m_iBreakStampMatchPosition;
      char m_szBreakStamp[24];

      u32 m_StatsAudioInputComputedBps;
      u32 m_StatsTmpAudioInputReadBytes;
      u32 m_StatsTimeLastComputeAudioInputBps;
};

