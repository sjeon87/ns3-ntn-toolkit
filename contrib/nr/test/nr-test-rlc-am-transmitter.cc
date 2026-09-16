/*
 * Copyright (c) 2011 Centre Tecnologic de Telecomunicacions de Catalunya (CTTC)
 *
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Author: Manuel Requena <manuel.requena@cttc.es>
 */

#include "nr-test-rlc-am-transmitter.h"

#include "nr-test-entities.h"

#include "ns3/callback.h"
#include "ns3/log.h"
#include "ns3/nr-rlc-am-header.h"
#include "ns3/nr-rlc-am.h"
#include "ns3/nr-rlc-header.h"
#include "ns3/simulator.h"

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("NrRlcAmTransmitterTest");

/**
 * TestSuite 4.1.1 RLC AM: Only transmitter
 */

NrRlcAmTransmitterTestSuite::NrRlcAmTransmitterTestSuite()
    : TestSuite("nr-rlc-am-transmitter", Type::SYSTEM)
{
    // LogLevel logLevel = (LogLevel)(LOG_PREFIX_FUNC | LOG_PREFIX_TIME | LOG_LEVEL_ALL);
    // LogComponentEnable ("NrRlcAmTransmitterTest", logLevel);

    AddTestCase(new NrRlcAmTransmitterOneSduTestCase("One SDU, one PDU"),
                TestCase::Duration::QUICK);
    AddTestCase(new NrRlcAmTransmitterSegmentationTestCase("Segmentation"),
                TestCase::Duration::QUICK);
    AddTestCase(new NrRlcAmTransmitterConcatenationTestCase("Concatenation"),
                TestCase::Duration::QUICK);
    AddTestCase(new NrRlcAmTransmitterResegmentationTestCase("Resegmentation"),
                TestCase::Duration::QUICK);
    AddTestCase(new NrRlcAmTransmitterReportBufferStatusTestCase("ReportBufferStatus primitive"),
                TestCase::Duration::QUICK);
}

/**
 * \ingroup nr-test
 * Static variable for test initialization
 */
static NrRlcAmTransmitterTestSuite nrRlcAmTransmitterTestSuite;

NrRlcAmTransmitterTestCase::NrRlcAmTransmitterTestCase(std::string name)
    : TestCase(name)
{
}

NrRlcAmTransmitterTestCase::~NrRlcAmTransmitterTestCase()
{
}

void
NrRlcAmTransmitterTestCase::DoRun()
{
    // LogLevel logLevel = (LogLevel)(LOG_PREFIX_FUNC | LOG_PREFIX_TIME | LOG_LEVEL_ALL);
    // LogComponentEnable ("NrRlcAmTransmitterTest", logLevel);
    // LogComponentEnable ("NrTestEntities", logLevel);
    // LogComponentEnable ("NrRlc", logLevel);
    // LogComponentEnable ("NrRlcAm", logLevel);
    // LogComponentEnable ("NrRlcHeader", logLevel);

    uint16_t rnti = 1111;
    uint8_t lcid = 222;

    Packet::EnablePrinting();

    // Create topology

    // Create transmission PDCP test entity
    txPdcp = CreateObject<NrTestPdcp>();

    // Create transmission RLC entity
    txRlc = CreateObject<NrRlcAm>();
    txRlc->SetRnti(rnti);
    txRlc->SetLcId(lcid);

    // Create transmission MAC test entity
    txMac = CreateObject<NrTestMac>();
    txMac->SetRlcHeaderType(NrTestMac::AM_RLC_HEADER);

    // Connect SAPs: PDCP (TX) <-> RLC (Tx) <-> MAC (Tx)
    txPdcp->SetNrRlcSapProvider(txRlc->GetNrRlcSapProvider());
    txRlc->SetNrRlcSapUser(txPdcp->GetNrRlcSapUser());

    txRlc->SetNrMacSapProvider(txMac->GetNrMacSapProvider());
    txMac->SetNrMacSapUser(txRlc->GetNrMacSapUser());
}

void
NrRlcAmTransmitterTestCase::CheckDataReceived(Time time,
                                              std::string shouldReceived,
                                              std::string assertMsg)
{
    Simulator::Schedule(time,
                        &NrRlcAmTransmitterTestCase::DoCheckDataReceived,
                        this,
                        shouldReceived,
                        assertMsg);
}

void
NrRlcAmTransmitterTestCase::DoCheckDataReceived(std::string shouldReceived, std::string assertMsg)
{
    NS_TEST_ASSERT_MSG_EQ(shouldReceived, txMac->GetDataReceived(), assertMsg);
}

/**
 * Test 4.1.1.1 One SDU, One PDU
 */
NrRlcAmTransmitterOneSduTestCase::NrRlcAmTransmitterOneSduTestCase(std::string name)
    : NrRlcAmTransmitterTestCase(name)
{
}

NrRlcAmTransmitterOneSduTestCase::~NrRlcAmTransmitterOneSduTestCase()
{
}

void
NrRlcAmTransmitterOneSduTestCase::DoRun()
{
    // Create topology
    NrRlcAmTransmitterTestCase::DoRun();

    //
    // a) One SDU generates one PDU
    //

    // PDCP entity sends data
    txPdcp->SendData(Seconds(0.100), "ABCDEFGHIJKLMNOPQRSTUVWXYZ");

    txMac->SendTxOpportunity(Seconds(0.150), 30);
    CheckDataReceived(Seconds(0.200), "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "SDU is not OK");

    Simulator::Stop(Seconds(0.3));
    Simulator::Run();
    Simulator::Destroy();
}

/**
 * Test 4.1.1.2 Segmentation (One SDU => n PDUs)
 */
NrRlcAmTransmitterSegmentationTestCase::NrRlcAmTransmitterSegmentationTestCase(std::string name)
    : NrRlcAmTransmitterTestCase(name)
{
}

NrRlcAmTransmitterSegmentationTestCase::~NrRlcAmTransmitterSegmentationTestCase()
{
}

void
NrRlcAmTransmitterSegmentationTestCase::DoRun()
{
    // Create topology
    NrRlcAmTransmitterTestCase::DoRun();

    //
    // b) Segmentation: one SDU generates n PDUs
    //

    // PDCP entity sends data
    txPdcp->SendData(Seconds(0.100), "ABCDEFGHIJKLMNOPQRSTUVWXYZZ");

    // MAC entity sends small TxOpp to RLC entity generating four segments
    txMac->SendTxOpportunity(Seconds(0.150), 12);
    CheckDataReceived(Seconds(0.200), "ABCDEFGH", "Segment #1 is not OK");

    txMac->SendTxOpportunity(Seconds(0.250), 12);
    CheckDataReceived(Seconds(0.300), "IJKLMNOP", "Segment #2 is not OK");

    txMac->SendTxOpportunity(Seconds(0.350), 12);
    CheckDataReceived(Seconds(0.400), "QRSTUVWX", "Segment #3 is not OK");

    txMac->SendTxOpportunity(Seconds(0.450), 7);
    CheckDataReceived(Seconds(0.500), "YZZ", "Segment #4 is not OK");

    Simulator::Stop(Seconds(0.6));
    Simulator::Run();
    Simulator::Destroy();
}

/**
 * Test 4.1.1.3 Concatenation (n SDUs => One PDU)
 */
NrRlcAmTransmitterConcatenationTestCase::NrRlcAmTransmitterConcatenationTestCase(std::string name)
    : NrRlcAmTransmitterTestCase(name)
{
}

NrRlcAmTransmitterConcatenationTestCase::~NrRlcAmTransmitterConcatenationTestCase()
{
}

void
NrRlcAmTransmitterConcatenationTestCase::DoRun()
{
    // Create topology
    NrRlcAmTransmitterTestCase::DoRun();

    //
    // c) Concatenation: n SDUs generate one PDU
    //

    // PDCP entity sends three data packets
    txPdcp->SendData(Seconds(0.100), "ABCDEFGH");
    txPdcp->SendData(Seconds(0.150), "IJKLMNOPQR");
    txPdcp->SendData(Seconds(0.200), "STUVWXYZ");

    // MAC entity sends TxOpp to RLC entity generating only one concatenated PDU

    txMac->SendTxOpportunity(Seconds(0.250), 33);
    CheckDataReceived(Seconds(0.300), "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "Concatenation is not OK");

    Simulator::Stop(Seconds(0.4));
    Simulator::Run();
    Simulator::Destroy();
}

/**
 * Test 4.1.1.4 Report Buffer Status (test primitive parameters)
 */
NrRlcAmTransmitterReportBufferStatusTestCase::NrRlcAmTransmitterReportBufferStatusTestCase(
    std::string name)
    : NrRlcAmTransmitterTestCase(name)
{
}

NrRlcAmTransmitterReportBufferStatusTestCase::~NrRlcAmTransmitterReportBufferStatusTestCase()
{
}

void
NrRlcAmTransmitterReportBufferStatusTestCase::DoRun()
{
    // Create topology
    NrRlcAmTransmitterTestCase::DoRun();

    //
    // d) Test the parameters of the ReportBufferStatus primitive
    //

    //   txMac->SendTxOpportunity (Seconds (0.1), (2+2) + (10+6));

    // PDCP entity sends data
    txPdcp->SendData(Seconds(0.100), "ABCDEFGHIJ"); // 10
    txPdcp->SendData(Seconds(0.150), "KLMNOPQRS");  // 9
    txPdcp->SendData(Seconds(0.200), "TUVWXYZ");    // 7

    txMac->SendTxOpportunity(Seconds(0.250), (4 + 2) + (10 + 6));
    CheckDataReceived(Seconds(0.300), "ABCDEFGHIJKLMNOP", "SDU #1 is not OK");

    txPdcp->SendData(Seconds(0.350), "ABCDEFGH");     // 8
    txPdcp->SendData(Seconds(0.400), "IJKLMNOPQRST"); // 12
    txPdcp->SendData(Seconds(0.450), "UVWXYZ");       // 6

    txMac->SendTxOpportunity(Seconds(0.500), 4 + 3);
    CheckDataReceived(Seconds(0.550), "QRS", "SDU #2 is not OK");

    txPdcp->SendData(Seconds(0.600), "ABCDEFGH");     // 8
    txPdcp->SendData(Seconds(0.650), "IJKLMNOPQRST"); // 12
    txPdcp->SendData(Seconds(0.700), "UVWXYZ");       // 6

    txPdcp->SendData(Seconds(0.750), "ABCDEFGHIJ"); // 10
    txPdcp->SendData(Seconds(0.800), "KLMNOPQRST"); // 10
    txPdcp->SendData(Seconds(0.850), "UVWXYZ");     // 6

    txMac->SendTxOpportunity(Seconds(0.900), 4 + 7);
    CheckDataReceived(Seconds(0.950), "TUVWXYZ", "SDU #3 is not OK");

    txMac->SendTxOpportunity(Seconds(1.000), (4 + 2) + (8 + 2));
    CheckDataReceived(Seconds(1.050), "ABCDEFGHIJ", "SDU #4 is not OK");

    txPdcp->SendData(Seconds(1.100), "ABCDEFGHIJ");  // 10
    txPdcp->SendData(Seconds(1.150), "KLMNOPQRSTU"); // 11
    txPdcp->SendData(Seconds(1.200), "VWXYZ");       // 5

    txMac->SendTxOpportunity(Seconds(1.250), 4 + 3);
    CheckDataReceived(Seconds(1.300), "KLM", "SDU #5 is not OK");

    txMac->SendTxOpportunity(Seconds(1.350), 4 + 3);
    CheckDataReceived(Seconds(1.400), "NOP", "SDU #6 is not OK");

    txMac->SendTxOpportunity(Seconds(1.450), 4 + 4);
    CheckDataReceived(Seconds(1.500), "QRST", "SDU #7 is not OK");

    txMac->SendTxOpportunity(Seconds(1.550),
                             (4 + 2 + 1 + 2 + 1 + 2 + 1) + (6 + 8 + 12 + 6 + 10 + 10 + 3));
    CheckDataReceived(Seconds(1.600),
                      "UVWXYZABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVW",
                      "SDU #8 is not OK");

    txMac->SendTxOpportunity(Seconds(1.650), (4 + 2 + 1 + 2) + (3 + 10 + 10 + 7));
    CheckDataReceived(Seconds(1.700), "XYZABCDEFGHIJKLMNOPQRSTUVWXYZ", "SDU #9 is not OK");

    Simulator::Stop(Seconds(2));
    Simulator::Run();
    Simulator::Destroy();
}

/**
 * Test 4.1.1.4 Resegmentation of retransmitted AMD PDUs (TS 36.322 5.2.1)
 *
 * A 20-byte SDU is transmitted once in a 24-byte opportunity (4-byte AM
 * header + 20-byte payload) with the poll bit set, since the txon buffer
 * drains. The forwarder drops the original, so the receiver never sees the
 * poll and sends no STATUS; instead the TX poll-retransmit timer expires
 * (TS 36.322 5.2.2.3) and moves the PDU to the retx buffer. Three subsequent
 * 12-byte opportunities are each too small for the 24 B original, so each
 * must carry an RLC PDU segment (RF=1) with 8/8/4 B of payload. The SO chain
 * (0/8/16, LSF 0/0/1) must tile the original payload exactly once; the
 * receiver reassembles the segments and delivers the SDU to PDCP.
 */
NrRlcAmTransmitterResegmentationTestCase::NrRlcAmTransmitterResegmentationTestCase(
    std::string name)
    : NrRlcAmTransmitterTestCase(name)
{
}

NrRlcAmTransmitterResegmentationTestCase::NrRlcAmTransmitterResegmentationTestCase()
    : NrRlcAmTransmitterTestCase("Resegmentation")
{
}

NrRlcAmTransmitterResegmentationTestCase::~NrRlcAmTransmitterResegmentationTestCase()
{
}

/**
 * Lossy TX->RX MAC SAP provider for the resegmentation test.
 *
 * Drops the first full-size AMD PDU (RF=0) so the receiver is forced to NACK
 * SN 0; forwards every resegment (RF=1) and records the segment payloads for
 * the SO-contiguity and reassembly checks.
 */
class NrRlcAmTransmitterResegmentationTestCase::TxToRxMacProvider : public NrMacSapProvider
{
  public:
    TxToRxMacProvider(NrRlcAmTransmitterResegmentationTestCase* testCase)
        : m_testCase(testCase)
    {
    }

    void TransmitPdu(TransmitPduParameters params) override
    {
        Ptr<Packet> copy = params.pdu->Copy();
        NrRlcAmHeader header;
        copy->RemoveHeader(header);
        if (header.IsDataPdu() && header.GetResegmentationFlag() == NrRlcAmHeader::PDU)
        {
            return; // lose the original on purpose; resegments must recover it
        }
        if (header.IsDataPdu())
        {
            uint32_t len = copy->GetSize();
            auto buf = new uint8_t[len];
            copy->CopyData(buf, len);
            m_segData.emplace_back(reinterpret_cast<char*>(buf), len);
            delete[] buf;
            m_segSo.push_back(header.GetSegmentOffset());
            m_segLsf.push_back(header.GetLastSegmentFlag());
        }
        NrMacSapUser::ReceivePduParameters rxPduParams;
        rxPduParams.p = params.pdu->Copy();
        rxPduParams.rnti = params.rnti;
        rxPduParams.lcid = params.lcid;
        Simulator::ScheduleNow(&NrMacSapUser::ReceivePdu,
                               m_testCase->m_rxRlc->GetNrMacSapUser(),
                               rxPduParams);
    }

    void ReportBufferStatus(ReportBufferStatusParameters params) override
    {
        // Small (12 B) grants are scheduled explicitly by the test body.
        (void)params;
    }

    std::vector<std::string> m_segData; ///< forwarded segment payloads
    std::vector<uint16_t> m_segSo;      ///< forwarded segment offsets
    std::vector<uint8_t> m_segLsf;      ///< forwarded segment LSF flags

  private:
    NrRlcAmTransmitterResegmentationTestCase* m_testCase;
};

/**
 * Lossless RX->TX MAC SAP provider for the resegmentation test: forwards
 * STATUS PDUs back to the TX RLC.
 */
class NrRlcAmTransmitterResegmentationTestCase::RxToTxMacProvider : public NrMacSapProvider
{
  public:
    RxToTxMacProvider(NrRlcAmTransmitterResegmentationTestCase* testCase)
        : m_testCase(testCase),
          m_statusCount(0)
    {
    }

    void TransmitPdu(TransmitPduParameters params) override
    {
        Ptr<Packet> copy = params.pdu->Copy();
        NrRlcAmHeader header;
        copy->RemoveHeader(header);
        if (header.IsControlPdu())
        {
            m_statusCount++;
        }
        NrMacSapUser::ReceivePduParameters rxPduParams;
        rxPduParams.p = params.pdu->Copy();
        rxPduParams.rnti = params.rnti;
        rxPduParams.lcid = params.lcid;
        Simulator::ScheduleNow(&NrMacSapUser::ReceivePdu,
                               m_testCase->txRlc->GetNrMacSapUser(),
                               rxPduParams);
    }

    void ReportBufferStatus(ReportBufferStatusParameters params) override
    {
        (void)params;
    }

    uint32_t m_statusCount; ///< number of STATUS PDUs forwarded

  private:
    NrRlcAmTransmitterResegmentationTestCase* m_testCase;
};

void
NrRlcAmTransmitterResegmentationTestCase::DoRun()
{
    uint16_t rnti = 1111;
    uint8_t lcid = 222;

    Packet::EnablePrinting();

    txPdcp = CreateObject<NrTestPdcp>();
    txRlc = CreateObject<NrRlcAm>();
    txRlc->SetRnti(rnti);
    txRlc->SetLcId(lcid);
    txPdcp->SetNrRlcSapProvider(txRlc->GetNrRlcSapProvider());
    txRlc->SetNrRlcSapUser(txPdcp->GetNrRlcSapUser());
    auto txMacProvider = new TxToRxMacProvider(this);
    txRlc->SetNrMacSapProvider(txMacProvider);
    txMac = CreateObject<NrTestMac>();
    txMac->SetNrMacSapUser(txRlc->GetNrMacSapUser());

    m_rxPdcp = CreateObject<NrTestPdcp>();
    m_rxRlc = CreateObject<NrRlcAm>();
    m_rxRlc->SetRnti(rnti);
    m_rxRlc->SetLcId(lcid);
    m_rxPdcp->SetNrRlcSapProvider(m_rxRlc->GetNrRlcSapProvider());
    m_rxRlc->SetNrRlcSapUser(m_rxPdcp->GetNrRlcSapUser());
    auto rxMacProvider = new RxToTxMacProvider(this);
    m_rxRlc->SetNrMacSapProvider(rxMacProvider);
    auto rxMacStub = CreateObject<NrTestMac>();
    rxMacStub->SetNrMacSapUser(m_rxRlc->GetNrMacSapUser());

    txPdcp->SendData(Seconds(0.100), "ABCDEFGHIJKLMNOPQRST");
    // Full-size opportunity: whole 20 B SDU goes out as one PDU (4 B AM
    // header) with the poll bit set, since the txon buffer drains. The
    // forwarder drops it, so the receiver never sees the poll and sends no
    // STATUS; the TX poll-retransmit timer (20 ms default) then moves the
    // PDU to the retx buffer per TS 36.322 5.2.2.3.
    NrMacSapUser::TxOpportunityParameters txOp24(24, 0, 0, 0, rnti, lcid);
    Simulator::Schedule(Seconds(0.150),
                        &NrMacSapUser::NotifyTxOpportunity,
                        txRlc->GetNrMacSapUser(),
                        txOp24);
    // Small opportunities for the retransmission: each is too small for the
    // 24 B original, forcing an RLC PDU segment (RF=1, TS 36.322 5.2.1)
    // with 8/8/4 B of payload.
    NrMacSapUser::TxOpportunityParameters txOp12(12, 0, 0, 0, rnti, lcid);
    Simulator::Schedule(Seconds(0.300),
                        &NrMacSapUser::NotifyTxOpportunity,
                        txRlc->GetNrMacSapUser(),
                        txOp12);
    Simulator::Schedule(Seconds(0.400),
                        &NrMacSapUser::NotifyTxOpportunity,
                        txRlc->GetNrMacSapUser(),
                        txOp12);
    Simulator::Schedule(Seconds(0.500),
                        &NrMacSapUser::NotifyTxOpportunity,
                        txRlc->GetNrMacSapUser(),
                        txOp12);
    // Let the receiver answer the poll (set on the first segment) with a
    // STATUS PDU once all segments are in.
    NrMacSapUser::TxOpportunityParameters txOpStatus(16, 0, 0, 0, rnti, lcid);
    Simulator::Schedule(Seconds(0.700),
                        &NrMacSapUser::NotifyTxOpportunity,
                        m_rxRlc->GetNrMacSapUser(),
                        txOpStatus);

    Simulator::Stop(Seconds(1.0));
    Simulator::Run();

    NS_TEST_ASSERT_MSG_GT(rxMacProvider->m_statusCount,
                          0,
                          "receiver never sent a STATUS PDU");
    NS_TEST_ASSERT_MSG_EQ(txMacProvider->m_segData.size(),
                          3,
                          "expected exactly three resegments, got "
                              << txMacProvider->m_segData.size());
    if (txMacProvider->m_segData.size() == 3)
    {
        // SO chain must tile the original 20 B payload exactly once.
        NS_TEST_ASSERT_MSG_EQ(txMacProvider->m_segSo[0], 0, "first segment SO != 0");
        NS_TEST_ASSERT_MSG_EQ(txMacProvider->m_segLsf[0],
                              NrRlcAmHeader::NO_LAST_PDU_SEGMENT,
                              "first segment must not set LSF");
        NS_TEST_ASSERT_MSG_EQ(txMacProvider->m_segLsf[1],
                              NrRlcAmHeader::NO_LAST_PDU_SEGMENT,
                              "middle segment must not set LSF");
        NS_TEST_ASSERT_MSG_EQ(txMacProvider->m_segLsf[2],
                              NrRlcAmHeader::LAST_PDU_SEGMENT,
                              "last segment must set LSF");
        for (size_t i = 0; i + 1 < txMacProvider->m_segData.size(); ++i)
        {
            NS_TEST_ASSERT_MSG_EQ(
                txMacProvider->m_segSo[i + 1],
                txMacProvider->m_segSo[i] +
                    static_cast<uint16_t>(txMacProvider->m_segData[i].size()),
                "segment SO chain is not contiguous");
        }
        std::string reassembled = txMacProvider->m_segData[0] + txMacProvider->m_segData[1] +
                                  txMacProvider->m_segData[2];
        NS_TEST_ASSERT_MSG_EQ(reassembled,
                              "ABCDEFGHIJKLMNOPQRST",
                              "reassembled segments do not match original SDU");
    }
    NS_TEST_ASSERT_MSG_EQ(m_rxPdcp->GetDataReceived(),
                          "ABCDEFGHIJKLMNOPQRST",
                          "RX PDCP did not receive the reassembled SDU");

    delete txMacProvider;
    delete rxMacProvider;

    Simulator::Destroy();
}
