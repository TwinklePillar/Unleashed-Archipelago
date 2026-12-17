#include "SWAAP.h"

#include <ui/button_guide.h>

namespace SWAAP {
	class QTETrap : public TrapBase {
		public:
			double timer;
			double timeMax;
			std::vector<std::pair<EButtonIcon, double>> buttons;
			static void Draw();
			bool OnReceive(PPCContext& ctx, uint8_t* base, int trapID) override;
			bool Update(double dt, PPCContext& ctx, uint8_t* base) override;
	};
}
