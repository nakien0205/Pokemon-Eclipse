#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"

class FAutomationTestBase;

/** Gives each production-map Battle test its own play session. */
namespace BattleProductionPlaySessionTestSupport
{
	/** Opens FoundationMap in a play session, or reports an error and returns false. */
	bool OpenFoundationMap(FAutomationTestBase& Test);

	/**
	 * Queues the end of the current play session and waits until it is gone.
	 * Queue it last in every test that calls OpenFoundationMap: AutomationOpenMap
	 * reuses a running session of the same map, so a session left open would hand
	 * its changed Battle state to the next test.
	 */
	void EnqueueEndPlaySession(FAutomationTestBase& Test);
}

#endif
