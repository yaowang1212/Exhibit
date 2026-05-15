// Fill out your copyright notice in the Description page of Project Settings.


#include "Interactables/InteractableActorBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Core/ExhibitCharacter.h"
#include "Data/ItemData.h"
#include "Data/ItemDefinitionDataAsset.h"


// Sets default values
AInteractableActorBase::AInteractableActorBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	ExhibitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExhibitMesh"));
	check(ExhibitMesh!=nullptr);
	
	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
	check(SphereComponent!=nullptr);
	
	ExhibitMesh->SetupAttachment(SphereComponent);
	SphereComponent->SetSphereRadius(100.0f);
	
}

// Called when the game starts or when spawned
void AInteractableActorBase::BeginPlay()
{
	Super::BeginPlay();
	
	SphereComponent->OnComponentBeginOverlap.AddUniqueDynamic(this,&AInteractableActorBase::OnSphereBeginOverlap);
	SphereComponent->OnComponentEndOverlap.AddUniqueDynamic(this,&AInteractableActorBase::OnSphereEndOverlap);
	
	Initialize();
	
}

// Called every frame
void AInteractableActorBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AInteractableActorBase::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	FName ChangePropertyName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;

	if (ChangePropertyName == GET_MEMBER_NAME_CHECKED(AInteractableActorBase, ID) && InteractableDataTable)
	{
		// 根据 ID 查找数据表行
		const FItemDataDefinitionTable* TempTable = InteractableDataTable->FindRow<FItemDataDefinitionTable>(ID, ID.ToString());
		if (!TempTable)
		{
			UE_LOG(LogTemp, Warning, TEXT("PostEditChangeProperty: 未找到 ID '%s' 的数据表行"), *ID.ToString());
			return;
		}

		// 同步加载 DataAsset（如果未加载）
		UItemDefinitionDataAsset* TempItemDataAsset = TempTable->ItemDataAsset.LoadSynchronous();
		if (!TempItemDataAsset)
		{
			UE_LOG(LogTemp, Warning, TEXT("PostEditChangeProperty: 无法加载 ItemDataAsset (ID=%s)"), *ID.ToString());
			return;
		}
		
		ReferenceItem = TempItemDataAsset->CreateItemCopy(this);

		// 同步加载静态网格并设置
		UStaticMesh* LoadedMesh = TempItemDataAsset->ItemMesh.LoadSynchronous();
		if (LoadedMesh)
		{
			ExhibitMesh->SetStaticMesh(LoadedMesh);
			UE_LOG(LogTemp, Log, TEXT("PostEditChangeProperty: 成功设置网格 '%s'"), *LoadedMesh->GetName());
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("PostEditChangeProperty: 无法加载网格 (ID=%s)"), *ID.ToString());
		}
	}
}
void AInteractableActorBase::Initialize()
{
	GEngine->AddOnScreenDebugMessage(-1,5,FColor::Blue,TEXT("交互物体初始化"));
	
	if (InteractableDataTable && !ID.IsNone())
	{
		const FItemDataDefinitionTable* TempTableRow = InteractableDataTable->FindRow<FItemDataDefinitionTable>(ID,ID.ToString());
		if (!TempTableRow)
		{
			UE_LOG(LogTemp, Warning, TEXT("Initialize: 未找到 ID '%s'"), *ID.ToString());
			return;
		}
		
		UItemDefinitionDataAsset* TempItemDis = TempTableRow->ItemDataAsset.Get();
		if (!TempItemDis) // ✅ 检查空指针
		{
			UE_LOG(LogTemp, Warning, TEXT("Initialize: ItemDataAsset 未加载 (ID=%s)"), *ID.ToString());
			return;
		}
		
		ReferenceItem = TempItemDis->CreateItemCopy(this);
		
		if (TempItemDis->ItemMesh.IsValid())
		{
			ExhibitMesh->SetStaticMesh(TempItemDis->ItemMesh.Get());
		}else
		{
			UStaticMesh* tempMesh =TempItemDis->ItemMesh.LoadSynchronous();
			ExhibitMesh->SetStaticMesh(tempMesh);
		}
	}
}

void AInteractableActorBase::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	
	if (AExhibitCharacter* character = Cast<AExhibitCharacter>(OtherActor))
	{
		ItemAscending();
		GEngine->AddOnScreenDebugMessage(-1,5,FColor::Blue,FString::Printf(TEXT("角色触碰")));
		
	}
	
	
}

void AInteractableActorBase::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	
}

