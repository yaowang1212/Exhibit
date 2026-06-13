// Fill out your copyright notice in the Description page of Project Settings.


#include "Interactables/InteractableActorBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/WidgetComponent.h"
#include "Core/ExhibitPlayerController.h"
#include "Data/ItemData.h"
#include "Data/ItemDefinitionDataAsset.h"
#include "ExhibitGameInstance/SubSystem/AudioSFXSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "UI/Exhibit/UI_ExhibitNameWidget.h"

// Sets default values
AInteractableActorBase::AInteractableActorBase()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	ExhibitMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExhibitMesh"));
	check(ExhibitMesh!=nullptr);
	
	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
	check(SphereComponent!=nullptr);
	
	SphereComponent->SetupAttachment(RootComponent);
	ExhibitMesh->SetupAttachment(SphereComponent);
	SphereComponent->SetSphereRadius(100.0f);
	
	InteractableWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("InteractableWidget"));
	check(InteractableWidget!=nullptr);
	
	// 调整位置，把控件抬高到展品上方
	InteractableWidget->SetRelativeLocation(FVector(0.f, 0.f, 50.f));
	// 让控件始终面向玩家（Billboard效果）
	InteractableWidget->SetWidgetSpace(EWidgetSpace::Screen);
	InteractableWidget->SetupAttachment(SphereComponent);
	// 构造函数里默认隐藏
	InteractableWidget->SetVisibility(false);
	// 设置控件的绘制大小（单位是像素）
	// 提高渲染分辨率，字不会模糊
	InteractableWidget->SetDrawSize(FVector2D(500.f, 100.f));
	// 控制在屏幕上实际显示的大小
	InteractableWidget->SetRelativeScale3D(FVector(0.3f, 0.3f, 0.3f));
	
	// 球体响应自定义通道
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetCollisionObjectType(ECC_GameTraceChannel1);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Block);

	// 模型不响应射线
	ExhibitMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Ignore);
	
}

// Called when the game starts or when spawned
void AInteractableActorBase::BeginPlay()
{
	Super::BeginPlay();
	
	//绑定碰撞
	SphereComponent->OnComponentBeginOverlap.AddUniqueDynamic(this,&AInteractableActorBase::OnSphereBeginOverlap);
	SphereComponent->OnComponentEndOverlap.AddUniqueDynamic(this,&AInteractableActorBase::OnSphereEndOverlap);
	
	//初始化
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
	if (InteractableDataTable && !ID.IsNone())
	{
		const FItemDataDefinitionTable* TempTableRow = InteractableDataTable->FindRow<FItemDataDefinitionTable>(ID,ID.ToString());
		if (!TempTableRow)
		{
			UE_LOG(LogTemp, Warning, TEXT("Initialize: 未找到 ID '%s'"), *ID.ToString());
			return;
		}
		
		UItemDefinitionDataAsset* TempItemDis = TempTableRow->ItemDataAsset.LoadSynchronous();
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

void AInteractableActorBase::ShowWidget_Implementation()
{
	if (InteractableWidget)
	{
		InteractableWidget->SetVisibility(true);
		
		// 拿到 Widget 实例，转成我们的类型
		UUI_ExhibitNameWidget* NameWidget = Cast<UUI_ExhibitNameWidget>(InteractableWidget->GetWidget());
		if (NameWidget && ReferenceItem)
		{
			NameWidget->SetExhibitName(ReferenceItem->Name);
			NameWidget->SetInteractType(GetInteractTypeText());
		}
	}
	
}

void AInteractableActorBase::HideWidget_Implementation()
{
	if (InteractableWidget)
	{
		InteractableWidget->SetVisibility(false);
	}
}

FText AInteractableActorBase::GetInteractTypeText() const
{
	return FText::FromString(TEXT("可观看"));
}

void AInteractableActorBase::OnInteract_Implementation(AActor* Interactor)
{
	if (!ReferenceItem) return;

	// 播放交互音效
	if (UWorld* World = GetWorld())
	{
		if (UAudioSFXSubsystem* SFXSys = UGameplayStatics::GetGameInstance(World)->GetSubsystem<UAudioSFXSubsystem>())
		{
			SFXSys->PlayInteractSound(GetActorLocation());
		}
	}

	// 打开展品详情
	if (AExhibitPlayerController* PC = Cast<AExhibitPlayerController>(UGameplayStatics::GetPlayerController(GetWorld(), 0)))
	{
		PC->ShowExhibitDetail(ReferenceItem, this);
	}
}

void AInteractableActorBase::OnSphereBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                                                  UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	
	/*if (AExhibitCharacter* character = Cast<AExhibitCharacter>(OtherActor))
	{
		//ItemAscending();
		GEngine->AddOnScreenDebugMessage(-1,5,FColor::Blue,FString::Printf(TEXT("角色触碰")));
	}*/
}

void AInteractableActorBase::OnSphereEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	
}

