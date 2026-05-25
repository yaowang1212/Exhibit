// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/ExhibitCharacter.h"
#include "Camera/CameraComponent.h"
#include "InputAction.h"
#include "ExibitGameInstance/AudioMusicSubsystem.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interactables/InteractComponent.h"



// Sets default values
AExhibitCharacter::AExhibitCharacter()
{
	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	
	//创建摄像机组件
	playCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PlayCamera"));
	check(playCamera != nullptr);
	
	//附加到角色头部
	playCamera->SetupAttachment(RootComponent);
    
	// 摄像机跟随 Controller 旋转，而不是跟着 Mesh
	playCamera->bUsePawnControlRotation = true;

	// 模型本身不跟着 Controller 旋转
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = true;
	
	//创建交互组件
	InteractComp = CreateDefaultSubobject<UInteractComponent>("InteractComp");
	check(InteractComp != nullptr);
	
	GetCharacterMovement()->MaxWalkSpeed = 300.f;
	
	
}

// Called when the game starts or when spawned
void AExhibitCharacter::BeginPlay()
{
	Super::BeginPlay();
	
	GEngine->AddOnScreenDebugMessage(-1,5,FColor::Blue,TEXT("游戏角色加载"));
	
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer());
		if (Subsystem)
		{
			Subsystem->AddMappingContext(DefaultContext,0);
		}
	}
	
	if (UAudioMusicSubsystem* Music =
		GetGameInstance()->GetSubsystem<UAudioMusicSubsystem>())
	{
		Music->Play();
	}
	
}

// Called every frame
void AExhibitCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

// Called to bind functionality to input
void AExhibitCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	if (UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction,ETriggerEvent::Triggered,this,&AExhibitCharacter::Move);
		EnhancedInputComponent->BindAction(LookAction,ETriggerEvent::Triggered,this,&AExhibitCharacter::Look);
		EnhancedInputComponent->BindAction(InteractAction,ETriggerEvent::Started,this,&AExhibitCharacter::Interact);
	}
	
}

void AExhibitCharacter::Move(const FInputActionValue& value)
{
	const FVector2D Fvalue = value.Get<FVector2D>();
	if (Controller)
	{
		const FVector Right = GetActorRightVector();
		AddMovementInput(Right,Fvalue.X);
		
		const FVector Forward = GetActorForwardVector();
		AddMovementInput(Forward,Fvalue.Y);
	}
}

void AExhibitCharacter::Look(const FInputActionValue& value)
{
	const FVector2D LookAixValue = value.Get<FVector2D>();
	
	if (Controller)
	{
		AddControllerYawInput(LookAixValue.X* Sensitivity);
		AddControllerPitchInput(LookAixValue.Y* Sensitivity);
	}
}

void AExhibitCharacter::Interact()
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1,5,FColor::Blue,FString::Printf(TEXT("交互键触发")));
	}
	
	if (InteractComp)
	{
		InteractComp->TryInteract();
	}
}

