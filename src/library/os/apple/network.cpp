/*
 * network.cpp (macOS / iOS 适配实现)
 *
 * 与 linux/network.cpp 行为保持一致：跳过 loopback，按接口名去重，
 * MAC 从 AF_LINK 的 sockaddr_dl 读取，IPv4 从 AF_INET 读取。
 */

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <net/if_dl.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <string>
#include <map>
#include <algorithm>
#include <vector>

#include "../../base/logger.h"
#include "../../base/string_utils.h"
#include "../network.hpp"

namespace license {
namespace os {
using namespace std;

// 物理网卡（en0/en1...）优先，其余按名字排序。
// 注意：顺序必须确定，generate_pc_id 取的是第一个可用标识，
// 顺序不稳定会导致同一台机器每次生成的 hwid 不同，license 验签后比对 hwid 直接 mismatch。
static bool adapter_priority(const OsAdapterInfo &lhs, const OsAdapterInfo &rhs) {
	const string lname(lhs.description);
	const string rname(rhs.description);
	const bool l_physical = lname.compare(0, 2, "en") == 0;
	const bool r_physical = rname.compare(0, 2, "en") == 0;
	if (l_physical != r_physical) {
		return l_physical;
	}
	return lname < rname;
}

FUNCTION_RETURN getAdapterInfos(vector<OsAdapterInfo> &adapterInfos) {
	map<string, OsAdapterInfo> adapterByName;

	struct ifaddrs *ifaddr = nullptr;
	if (getifaddrs(&ifaddr) == -1 || ifaddr == nullptr) {
		LOG_WARN("getifaddrs failed == -1");
		return FUNC_RET_ERROR;
	}

	for (struct ifaddrs *ifa = ifaddr; ifa != nullptr; ifa = ifa->ifa_next) {
		if (ifa->ifa_addr == nullptr || (ifa->ifa_flags & IFF_LOOPBACK) != 0) {
			continue;
		}

		const string if_name(ifa->ifa_name, mstrnlen_s(ifa->ifa_name, LCC_ADAPTER_DESCRIPTION_LEN));
		if (adapterByName.find(if_name) == adapterByName.end()) {
			OsAdapterInfo newAdapter;
			memset(&newAdapter, 0, sizeof(OsAdapterInfo));
			mstrlcpy(&newAdapter.description[0], ifa->ifa_name, LCC_ADAPTER_DESCRIPTION_LEN);
			adapterByName[if_name] = newAdapter;
		}
		OsAdapterInfo *currentAdapter = &adapterByName.find(if_name)->second;

		const int family = ifa->ifa_addr->sa_family;
		if (family == AF_INET) {
			const struct sockaddr_in *s1 = reinterpret_cast<const struct sockaddr_in *>(ifa->ifa_addr);
			const in_addr_t iaddr = s1->sin_addr.s_addr;
			currentAdapter->ipv4_address[0] = (iaddr & 0x000000ff);
			currentAdapter->ipv4_address[1] = (iaddr & 0x0000ff00) >> 8;
			currentAdapter->ipv4_address[2] = (iaddr & 0x00ff0000) >> 16;
			currentAdapter->ipv4_address[3] = (iaddr & 0xff000000) >> 24;
		} else if (family == AF_LINK) {
			const struct sockaddr_dl *sdl = reinterpret_cast<const struct sockaddr_dl *>(ifa->ifa_addr);
			if (sdl->sdl_alen == 6) {
				const unsigned char *mac = reinterpret_cast<const unsigned char *>(LLADDR(sdl));
				for (int i = 0; i < 6; i++) {
					currentAdapter->mac_address[i] = mac[i];
				}
			}
		}
	}
	freeifaddrs(ifaddr);

	if (adapterByName.size() == 0) {
		return FUNC_RET_NOT_AVAIL;
	}

	adapterInfos.reserve(adapterByName.size());
	for (auto &it : adapterByName) {
		adapterInfos.push_back(it.second);
	}
	std::sort(adapterInfos.begin(), adapterInfos.end(), adapter_priority);
	return FUNC_RET_OK;
}

}  // namespace os
}  // namespace license
