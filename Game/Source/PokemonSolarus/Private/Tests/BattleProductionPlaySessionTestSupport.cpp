#include "BattleProductionPlaySessionTestSupport.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#if WITH_EDITOR
#include "Editor.h"
#endif

namespace BattleProductionPlaySessionTestSupportPrivate
{
	constexpr double EndPlaySessionTimeoutSeconds = 15.0;
	const TCHAR* const FoundationMapPath = TEXT("/Game/Maps/FoundationMap");

#if WITH_EDITOR
	class FEndPlaySessionCommand final : public IAutomationLatentCommand
	{
	public:
		explicit FEndPlaySessionCommand(FAutomationTestBase& InTest)
			: Test(InTest)
		{
		}

		virtual bool Update() override
		{
			if (!GEditor || !GEditor->PlayWorld)
			{
				return true;
			}
			if (RequestTimeSeconds <= 0.0)
			{
				RequestTimeSeconds = FPlatformTime::Seconds();
				GEditor->RequestEndPlayMap();
				return false;
			}
			if (FPlatformTime::Seconds() - RequestTimeSeconds
				< EndPlaySessionTimeoutSeconds)
			{
				return false;
			}
			Test.AddError(TEXT("Timed out waiting for the play session to end."));
			return true;
		}

	private:
		FAutomationTestBase& Test;
		double RequestTimeSeconds = 0.0;
	};
#endif
}

namespace BattleProductionPlaySessionTestSupport
{
	bool OpenFoundationMap(FAutomationTestBase& Test)
	{
		if (!AutomationOpenMap(BattleProductionPlaySessionTestSupportPrivate::FoundationMapPath))
		{
			Test.AddError(TEXT("AutomationOpenMap could not open /Game/Maps/FoundationMap."));
			return false;
		}
		return true;
	}

	void EnqueueEndPlaySession(FAutomationTestBase& Test)
	{
#if WITH_EDITOR
		FAutomationTestFramework::Get().EnqueueLatentCommand(
			MakeShared<BattleProductionPlaySessionTestSupportPrivate::FEndPlaySessionCommand>(Test));
#else
		(void)Test;
#endif
	}
}

#endif
