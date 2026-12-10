#pragma once

class RibbonBar;
class DockWorkspace;

namespace EtherCatRibbonSetup
{
/** 在此集中注册 Ribbon 分页与按钮；后期扩展主要改 ethercat_hmi/ribbon/EtherCatRibbonSetup.cpp */
void build(RibbonBar* ribbon, DockWorkspace* workspace);
} // namespace EtherCatRibbonSetup
