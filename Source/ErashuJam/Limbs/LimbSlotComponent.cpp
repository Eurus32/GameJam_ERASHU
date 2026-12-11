#include "LimbSlotComponent.h"

#include "LimbManagerComponent.h"

void ULimbSlotComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
    if (!bDestroyingHierarchy && !RuntimeId.IsNone())
    {
        if (ULimbManagerComponent* LimbManager = Manager.Get())
        {
            const FName RemovedId = RuntimeId;
            RuntimeId = NAME_None;
            LimbManager->HandleSlotDestroyed(RemovedId);
        }
    }
    Super::OnComponentDestroyed(bDestroyingHierarchy);
}
