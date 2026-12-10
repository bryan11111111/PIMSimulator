/***************************************************************************************************
 * Copyright (C) 2021 Samsung Electronics Co. LTD
 *
 * This software is a property of Samsung Electronics.
 * No part of this software, either material or conceptual may be copied or distributed,
 * transmitted, transcribed, stored in a retrieval system, or translated into any human
 * or computer language in any form by any means,electronic, mechanical, manual or otherwise,
 * or disclosed to third parties without the express written permission of Samsung Electronics.
 * (Use of the Software is restricted to non-commercial, personal or academic, research purpose
 * only)
 **************************************************************************************************/

#ifndef __PIM_KERNEL_GEN_H__
#define __PIM_KERNEL_GEN_H__

#include <vector>

#include "MultiChannelMemorySystem.h"
#include "PIMCmd.h"
#include "SystemConfiguration.h"
#include "tests/KernelAddrGen.h"

using namespace std;
using namespace DRAMSim;

// commands are written to an individual ekrnel

class IPIMCmd
{
  public:
    IPIMCmd(KernelType ktype) : kernelType(ktype) {}
    virtual vector<PIMCmd> generateKernel(int num_jump_to_be_taken,
                                          int num_jump_to_be_taken_odd_bank,
                                          int num_jump_to_be_taken_even_bank) = 0;

  protected:
    KernelType kernelType;
};

class EltwisePIMKernel : public IPIMCmd
{
  public:
    EltwisePIMKernel(KernelType ktype) : IPIMCmd(ktype) {}
    virtual vector<PIMCmd> generateKernel(int num_jump_to_be_taken,
                                          int num_jump_to_be_taken_odd_bank = 0,
                                          int num_jump_to_be_taken_even_bank = 0) override
    {
        vector<PIMCmd> pim_cmds;
        PIMCmdType pimType = getPIMCmdType();
        vector<PIMCmd> tmp_cmds{
            // this code never adds the two registers together.
            // instead, even bank is added to grf_a, and odd_bank to grf_b

            PIMCmd(PIMCmdType::FILL, PIMOpdType::GRF_A, PIMOpdType::EVEN_BANK), // fill vector register A with the contents of the even bank
            PIMCmd(pimType, PIMOpdType::GRF_A, PIMOpdType::GRF_A, PIMOpdType::EVEN_BANK, 1), // add/mul grf_a and even bank and store result in grf_a
            PIMCmd(PIMCmdType::NOP, 7), // nop 7 times (why 7?)
            PIMCmd(PIMCmdType::FILL, PIMOpdType::GRF_B, PIMOpdType::ODD_BANK), // fill grf b with odd bank
            PIMCmd(pimType, PIMOpdType::GRF_B, PIMOpdType::GRF_B, PIMOpdType::ODD_BANK, 1), // add/mul grf_b and odd_bank, and store in grf_b
            PIMCmd(PIMCmdType::NOP, 7)};
        pim_cmds.assign(tmp_cmds.begin(), tmp_cmds.end());
        if (num_jump_to_be_taken != 0)
        {
            pim_cmds.push_back(PIMCmd(PIMCmdType::JUMP, num_jump_to_be_taken, pim_cmds.size() + 1));
        }
        pim_cmds.push_back(PIMCmd(PIMCmdType::EXIT, 0));
        return pim_cmds;
    }

  private:
    PIMCmdType getPIMCmdType()
    {
        if (kernelType == KernelType::ADD)
            return PIMCmdType::ADD;
        else if (kernelType == KernelType::MUL)
            return PIMCmdType::MUL;
        else
            throw invalid_argument("Not supported element-wise operation");
    }
};

class EltwiseSwapPIMKernel : public IPIMCmd
{
  public:
    EltwiseSwapPIMKernel(KernelType ktype) : IPIMCmd(ktype) {}
    virtual vector<PIMCmd> generateKernel(int num_jump_to_be_taken,
                                          int num_jump_to_be_taken_odd_bank = 0,
                                          int num_jump_to_be_taken_even_bank = 0) override
    {
        vector<PIMCmd> pim_cmds;
        vector<PIMCmd> tmp_cmds{
            // copies even and odd banks.
            PIMCmd(PIMCmdType::CPY, PIMOpdType::EVEN_BANK, PIMOpdType::ODD_BANK),
            PIMCmd(PIMCmdType::NOP, 7)};
        pim_cmds.assign(tmp_cmds.begin(), tmp_cmds.end());
        return pim_cmds;
    }
};

// PIMCmd(PIMCmdType type, PIMOpdType dst, PIMOpdType src0, int is_auto = 0, int dst_idx = 0,
//         int src0_idx = 0, int src1_idx = 0, int is_relu = 0)
           
// PIMCmd(PIMCmdType type, PIMOpdType dst, PIMOpdType src0, PIMOpdType src1, int is_auto = 0,
//         int dst_idx = 0, int src0_idx = 0, int src1_idx = 0)

class ActPIMKernel : public IPIMCmd
{
  public:
    ActPIMKernel(KernelType ktype) : IPIMCmd(ktype) {}
    virtual vector<PIMCmd> generateKernel(int num_jump_to_be_taken,
                                          int num_jump_to_be_taken_odd_bank = 0,
                                          int num_jump_to_be_taken_even_bank = 0) override
    {
        vector<PIMCmd> pim_cmds;
        if (kernelType == KernelType::RELU)
        {
            vector<PIMCmd> tmp_cmds{
                PIMCmd(PIMCmdType::FILL, PIMOpdType::GRF_A, PIMOpdType::EVEN_BANK, 1, 0, 0, 0, 1),
                PIMCmd(PIMCmdType::NOP, 7),
                PIMCmd(PIMCmdType::FILL, PIMOpdType::GRF_B, PIMOpdType::ODD_BANK, 1, 0, 0, 0, 1),
                PIMCmd(PIMCmdType::NOP, 7)};
            pim_cmds.assign(tmp_cmds.begin(), tmp_cmds.end());
        }
        else
        {
            throw invalid_argument("Not supported activation");
        }
        if (num_jump_to_be_taken != 0)
        {
            pim_cmds.push_back(PIMCmd(PIMCmdType::JUMP, num_jump_to_be_taken, pim_cmds.size() + 1));
        }
        pim_cmds.push_back(PIMCmd(PIMCmdType::EXIT, 0));
        return pim_cmds;
    }
};

class GemvPIMKernel : public IPIMCmd
{
  public:
    GemvPIMKernel(KernelType ktype) : IPIMCmd(ktype) {}
    virtual vector<PIMCmd> generateKernel(int num_jump_to_be_taken,
                                          int num_jump_to_be_taken_odd_bank,
                                          int num_jump_to_be_taken_even_bank) override
    {
        vector<PIMCmd> pim_cmds;
        if (kernelType == KernelType::GEMV)
        {
            vector<PIMCmd> tmp_cmds{
                PIMCmd(PIMCmdType::MAC, PIMOpdType::GRF_B, PIMOpdType::GRF_A, PIMOpdType::EVEN_BANK,
                       1, 0, 0, 0),
                PIMCmd(PIMCmdType::JUMP, num_jump_to_be_taken_even_bank, 2),
                PIMCmd(PIMCmdType::MAC, PIMOpdType::GRF_B, PIMOpdType::GRF_A, PIMOpdType::ODD_BANK,
                       1, 0, 0, 0),
                PIMCmd(PIMCmdType::JUMP, num_jump_to_be_taken_odd_bank, 2),
                PIMCmd(PIMCmdType::NOP, 7),
            };
            pim_cmds.assign(tmp_cmds.begin(), tmp_cmds.end());
        }
        else if (kernelType == KernelType::GEMVTREE)
        {
            vector<PIMCmd> tmp_cmds{
                PIMCmd(PIMCmdType::MAC, PIMOpdType::GRF_B, PIMOpdType::GRF_A, PIMOpdType::EVEN_BANK,
                       1, 0, 0, 0),
                // FIXME: hard coding
                PIMCmd(PIMCmdType::JUMP, 7, 2), PIMCmd(PIMCmdType::NOP, 7),
                PIMCmd(PIMCmdType::MUL, PIMOpdType::GRF_B, PIMOpdType::GRF_B, PIMOpdType::EVEN_BANK,
                       1),
                PIMCmd(PIMCmdType::MAC, PIMOpdType::GRF_B, PIMOpdType::GRF_A, PIMOpdType::ODD_BANK,
                       1, 0, 0, 0),
                PIMCmd(PIMCmdType::JUMP, 7, 2), PIMCmd(PIMCmdType::NOP, 7),
                PIMCmd(PIMCmdType::MUL, PIMOpdType::GRF_B, PIMOpdType::GRF_B, PIMOpdType::EVEN_BANK,
                       1),
                // PIMCmd(PIMCmdType::JUMP, num_jump, 7), /*it used that tile is 2*/
            };
            pim_cmds.assign(tmp_cmds.begin(), tmp_cmds.end());
        }
        else
        {
            throw invalid_argument("Not supported gemv operation");
        }
        if (num_jump_to_be_taken != 0)
        {
            pim_cmds.push_back(PIMCmd(PIMCmdType::JUMP, num_jump_to_be_taken, pim_cmds.size() + 1));
        }
        pim_cmds.push_back(PIMCmd(PIMCmdType::EXIT, 0));
        return pim_cmds;
    }
};

class PIMCmdGen
{
  public:
    static vector<PIMCmd> getPIMCmds(KernelType ktype, int num_jump_to_be_taken,
                                     int num_jump_to_be_taken_odd_bank,
                                     int num_jump_to_be_taken_even_bank);
};

#endif  // __PIM_KERNEL_GEN_H__
