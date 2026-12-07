#include "Environment/DialogueCameraShot.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/SpringArmComponent.h"

namespace
{
FVector FacePoint(const ACharacter& Character)
{
    const USkeletalMeshComponent* Mesh = Character.GetMesh();
    if (Mesh && Mesh->Bounds.BoxExtent.Z > 0.0)
    {
        // Use the posed mesh height so a seated NPC's face stays in the shot.
        return Mesh->Bounds.Origin + FVector(0.0, 0.0, Mesh->Bounds.BoxExtent.Z * 0.66);
    }
    return Character.GetPawnViewLocation();
}

bool FaceIsCovered(const FVector& BlockerFace, const FVector& Eye, const FVector& Face)
{
    // Character visuals may have no collision. Check the head and shoulders separately.
    return FMath::PointDistToSegment(BlockerFace, Eye, Face) < 25.0
        || FMath::PointDistToSegment(BlockerFace - FVector(0.0, 0.0, 23.0), Eye, Face) < 27.0;
}

FVector2D ProjectFace(const FVector& Face, const FVector& Eye, const FRotationMatrix& View,
    double HalfWidth, double AspectRatio)
{
    const FVector Offset = Face - Eye;
    const double Depth = FMath::Max(1.0, Offset.Dot(View.GetUnitAxis(EAxis::X)));
    return FVector2D(Offset.Dot(View.GetUnitAxis(EAxis::Y)), Offset.Dot(View.GetUnitAxis(EAxis::Z)) * AspectRatio)
        / (Depth * HalfWidth);
}
}

TOptional<FDialogueCameraShot> FDialogueCameraShot::Find(const ACharacter& Wes, const ACharacter& Speaker,
    const USpringArmComponent& Boom, const FVector& CurrentEye, float AspectRatio)
{
    const FVector Facing = (Speaker.GetActorLocation() - Wes.GetActorLocation()).GetSafeNormal2D();
    if (Facing.IsNearlyZero())
    {
        return {};
    }

    const FVector Root = Boom.GetComponentLocation();
    const FVector WesFace = FacePoint(Wes);
    const FVector SpeakerFace = FacePoint(Speaker);
    const FVector SpeakerForward = Speaker.GetActorForwardVector().GetSafeNormal2D();
    const double PairDistance = FVector::Dist2D(Wes.GetActorLocation(), Speaker.GetActorLocation());
    const double Pullback = FMath::Clamp(148.0 + PairDistance * 0.31, 168.0, 205.0);
    const float FieldOfView = FMath::GetMappedRangeValueClamped(FVector2D(55.0, 165.0), FVector2D(68.0, 78.0), PairDistance);
    const double HalfWidth = FMath::Tan(FMath::DegreesToRadians(FieldOfView * 0.5));
    const float HeadroomTilt = FMath::RadiansToDegrees(FMath::Atan(0.27 * HalfWidth / AspectRatio));

    FCollisionQueryParams Query(SCENE_QUERY_STAT(DialogueCamera), false, &Wes);
    Query.AddIgnoredActor(&Speaker);
    TOptional<FDialogueCameraShot> Best;
    double BestScore = -TNumericLimits<double>::Max();
    const UWorld* World = Wes.GetWorld();
    static const FName OccluderTag(TEXT("DialogueCameraOccluder"));
    const double SceneRadiusSquared = FMath::Square(Pullback + PairDistance);
    TArray<FVector, TInlineAllocator<8>> OtherFaces;
    TArray<FBox, TInlineAllocator<4>> ForegroundProps;
    for (TActorIterator<AActor> It(World); It; ++It)
    {
        const AActor* Actor = *It;
        if (Actor == &Wes || Actor == &Speaker || Actor->IsHidden()
            || FVector::DistSquared2D(Root, Actor->GetActorLocation()) >= SceneRadiusSquared)
        {
            continue;
        }
        if (const ACharacter* Character = Cast<ACharacter>(Actor))
        {
            OtherFaces.Add(FacePoint(*Character));
        }
        else if (Actor->ActorHasTag(OccluderTag))
        {
            // A marked prop can obstruct the picture even when the player can walk through it.
            FVector Center, Extent;
            Actor->GetActorBounds(false, Center, Extent);
            ForegroundProps.Emplace(Center - Extent, Center + Extent);
        }
    }

    // Check both shoulders and two heights. Prefer a clear conversation over a wide orbit.
    for (const double ExtraHeight : {0.0, 26.0})
    {
        const double EyeZ = FMath::Max(WesFace.Z, SpeakerFace.Z) + 16.0 + ExtraHeight;
        const FVector PivotOffset(0.0, 0.0, FMath::Max(52.0, WesFace.Z - Root.Z + ExtraHeight * 0.5));
        const FVector Pivot = Root + PivotOffset;
        for (const double Angle : {-59.0, 59.0, -40.0, 40.0, -21.0, 21.0, 0.0})
        {
            FVector Eye = Wes.GetActorLocation() - Facing.RotateAngleAxis(Angle, FVector::UpVector) * Pullback;
            Eye.Z = EyeZ;
            FHitResult Hit;
            if (World->SweepSingleByChannel(Hit, Pivot, Eye, FQuat::Identity, Boom.ProbeChannel,
                FCollisionShape::MakeSphere(Boom.ProbeSize), Query))
            {
                Eye = FMath::Lerp(Pivot, Hit.Location, 0.98);
            }
            if (FVector::Dist2D(Eye, WesFace) < 100.0)
            {
                continue;
            }

            // Average the sightlines to give both faces room even when one is closer to the lens.
            FRotator View = ((WesFace - Eye).GetSafeNormal() + (SpeakerFace - Eye).GetSafeNormal()).Rotation();
            View.Pitch -= HeadroomTilt;
            const FRotationMatrix Axes(View);
            const FVector2D WesOnScreen = ProjectFace(WesFace, Eye, Axes, HalfWidth, AspectRatio);
            const FVector2D SpeakerOnScreen = ProjectFace(SpeakerFace, Eye, Axes, HalfWidth, AspectRatio);
            const double Separation = FMath::Abs(WesOnScreen.X - SpeakerOnScreen.X);
            bool bWesHidden = World->LineTraceTestByChannel(Eye, WesFace, ECC_Visibility, Query);
            bool bSpeakerHidden = World->LineTraceTestByChannel(Eye, SpeakerFace, ECC_Visibility, Query)
                || FaceIsCovered(WesFace, Eye, SpeakerFace);
            double ForegroundPenalty = 0.0;
            for (const FVector& OtherFace : OtherFaces)
            {
                bWesHidden = bWesHidden || FaceIsCovered(OtherFace, Eye, WesFace);
                bSpeakerHidden = bSpeakerHidden || FaceIsCovered(OtherFace, Eye, SpeakerFace);

                // Keep a nearby bystander from dominating the center of an otherwise clear shot.
                const double Depth = (OtherFace - Eye).Dot(Axes.GetUnitAxis(EAxis::X));
                if (Depth > 10.0 && Depth < 125.0)
                {
                    const FVector2D OnScreen = ProjectFace(OtherFace, Eye, Axes, HalfWidth, AspectRatio);
                    if (FMath::Abs(OnScreen.X) < 0.60 && FMath::Abs(OnScreen.Y) < 0.78)
                    {
                        ForegroundPenalty += 6.0 * (1.0 - Depth / 125.0);
                    }
                }
            }
            for (const FBox& Prop : ForegroundProps)
            {
                // Give the face and chest some breathing room around the prop's silhouette.
                const FBox Silhouette = Prop.ExpandBy(9.0);
                const FVector Chest = SpeakerFace - FVector(0.0, 0.0, 30.0);
                bWesHidden |= FMath::LineBoxIntersection(Silhouette, Eye, WesFace, WesFace - Eye);
                bSpeakerHidden |= FMath::LineBoxIntersection(Silhouette, Eye, SpeakerFace, SpeakerFace - Eye);
                if (FMath::LineBoxIntersection(Silhouette, Eye, Chest, Chest - Eye))
                {
                    ForegroundPenalty += 9.0;
                }
            }
            const double SpeakerFront = SpeakerForward.Dot((Eye - SpeakerFace).GetSafeNormal2D());
            const double LowestFace = FMath::Min(WesOnScreen.Y, SpeakerOnScreen.Y);
            const double HighestFace = FMath::Max(WesOnScreen.Y, SpeakerOnScreen.Y);
            const double EdgePenalty = FMath::Max(0.0, 0.04 - LowestFace) + FMath::Max(0.0, HighestFace - 0.72);
            const double Score = 7.0 * FMath::Min(Separation, 0.48) + 1.3 * SpeakerFront - 5.0 * EdgePenalty
                - 0.003 * FVector::Dist(Eye, CurrentEye) - 0.007 * ExtraHeight - ForegroundPenalty
                - (bWesHidden ? 7.0 : 0.0) - (bSpeakerHidden ? 15.0 : 0.0);

            if (Score > BestScore)
            {
                BestScore = Score;
                Best = FDialogueCameraShot{Eye - Root, PivotOffset, View, FieldOfView};
            }
        }
    }
    return Best;
}
