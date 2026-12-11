/*
 * cpu_info.cpp (macOS 适配实现)
 *
 * Linux 版依赖 <cpuid.h>，macOS 没有该头文件，这里改用 sysctl 读取：
 *  - hw.model / machdep.cpu.brand_string 取厂商与型号描述
 *  - kern.hv_vmm_present 判断是否运行在 hypervisor 之上
 */

#include <sys/sysctl.h>
#include <sys/types.h>
#include <string>
#include <cstring>

#include "../cpu_info.hpp"

namespace license {
namespace os {
using namespace std;

static string sysctl_string(const char *name) {
	size_t size = 0;
	if (sysctlbyname(name, nullptr, &size, nullptr, 0) != 0 || size == 0) {
		return string();
	}
	string value(size, '\0');
	if (sysctlbyname(name, &value[0], &size, nullptr, 0) != 0) {
		return string();
	}
	value.resize(strlen(value.c_str()));
	return value;
}

static int sysctl_int(const char *name, int fallback) {
	int value = fallback;
	size_t size = sizeof(value);
	if (sysctlbyname(name, &value, &size, nullptr, 0) != 0) {
		return fallback;
	}
	return value;
}

// Apple Silicon 没有 machdep.cpu.* 节点，用 hw.model 兜底，保证非空
static string cpu_vendor() {
	string vendor = sysctl_string("machdep.cpu.vendor");
	if (vendor.empty()) {
		vendor = sysctl_string("hw.model");
	}
	return vendor;
}

static string cpu_brand() {
	string brand = sysctl_string("machdep.cpu.brand_string");
	if (brand.empty()) {
		brand = sysctl_string("hw.model");
	}
	return brand;
}

CpuInfo::CpuInfo() : m_vendor(cpu_vendor()), m_brand(cpu_brand()) {}

CpuInfo::~CpuInfo() {}

bool CpuInfo::is_hypervisor_set() const { return sysctl_int("kern.hv_vmm_present", 0) != 0; }

uint32_t CpuInfo::model() const {
	const int family = sysctl_int("machdep.cpu.family", 0);
	const int model = sysctl_int("machdep.cpu.model", 0);
	const int stepping = sysctl_int("machdep.cpu.stepping", 0);
	return static_cast<uint32_t>(((family & 0xF) << 8) | ((model & 0xF) << 4) | (stepping & 0xF));
}

}  // namespace os
}  // namespace license
