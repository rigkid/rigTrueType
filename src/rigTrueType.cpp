#include "rigTrueType.h"

#include "core/pack/PackRegistry.h"

#include <spdlog/spdlog.h>

namespace rigkit {

rigTrueType::rigTrueType() : IPack("rigTrueType") {}

bool rigTrueType::init() {
	spdlog::info("[rigTrueType] init");
	return true;
}

void rigTrueType::setup() {
	spdlog::info("[rigTrueType] setup (Face load / stamp / outline)");
}

} // namespace rigkit

namespace {
struct rigTrueTypeRegistrar {
	rigTrueTypeRegistrar() {
		rigkit::PackRegistry::instance().addFactory("rigTrueType", []() {
			return std::shared_ptr<rigkit::IPack>(std::make_shared<rigkit::rigTrueType>());
		});
	}
};
static rigTrueTypeRegistrar rigTrueType_auto_reg;
} // namespace
