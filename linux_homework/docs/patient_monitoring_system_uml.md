# 患者监护系统 UML 设计文档

## 1. 用例图 (Use Case Diagram)

```plantuml
@startuml
left to right direction

actor 护士 as Nurse
actor "病人/传感器" as Patient

rectangle "患者监护系统" {
    usecase "接收生理信号" as UC1
    usecase "定时记录患者日志" as UC2
    usecase "监测生理信号" as UC3
    usecase "发出警告信息" as UC4
    usecase "打印病情报告" as UC5
    usecase "检查安全范围" as UC6
    usecase "接收脉搏信号" as UC7
    usecase "接收体温信号" as UC8
    usecase "接收血压信号" as UC9
    usecase "接收心电图信号" as UC10
}

' 关联关系（Association）
Patient --> UC1
Patient --> UC7
Patient --> UC8
Patient --> UC9
Patient --> UC10
Nurse --> UC5
Nurse --> UC4

' 包含关系（Include）
UC3 ..> UC1 : <<include>>
UC3 ..> UC6 : <<include>>
UC2 ..> UC1 : <<include>>

' 扩展关系（Extend）
UC4 ..> UC3 : <<extend>>

' 泛化关系（Generalization）
UC7 --|> UC1
UC8 --|> UC1
UC9 --|> UC1
UC10 --|> UC1

@enduml
```

### 用例说明

1. **接收生理信号**：系统接收来自病人/传感器的生理信号（脉搏、体温、血压、心电图等）
2. **定时记录患者日志**：系统定时记录病人情况以形成患者日志
3. **监测生理信号**：系统监测接收到的生理信号
4. **发出警告信息**：当生理信号超出安全范围时，向值班护士发出警告信息
5. **打印病情报告**：护士请求系统打印指定病人的病情报告
6. **检查安全范围**：检查生理信号是否在医生规定的安全范围内
7. **接收脉搏信号**：接收病人的脉搏信号（继承自接收生理信号）
8. **接收体温信号**：接收病人的体温信号（继承自接收生理信号）
9. **接收血压信号**：接收病人的血压信号（继承自接收生理信号）
10. **接收心电图信号**：接收病人的心电图信号（继承自接收生理信号）

### 关系说明

- **关联关系（Association）**：
  - 病人/传感器 ↔ 接收生理信号
  - 护士 ↔ 打印病情报告
  - 护士 ↔ 发出警告信息

- **包含关系（Include）**：
  - 监测生理信号 → 接收生理信号（监测时必须先接收信号）
  - 监测生理信号 → 检查安全范围（监测时必须检查安全范围）
  - 定时记录患者日志 → 接收生理信号（记录时必须先接收信号）

- **扩展关系（Extend）**：
  - 发出警告信息 → 监测生理信号（当超出安全范围时扩展）

- **泛化关系（Generalization）**：
  - 接收脉搏信号 → 接收生理信号（接收脉搏信号是接收生理信号的一种具体类型）
  - 接收体温信号 → 接收生理信号（接收体温信号是接收生理信号的一种具体类型）
  - 接收血压信号 → 接收生理信号（接收血压信号是接收生理信号的一种具体类型）
  - 接收心电图信号 → 接收生理信号（接收心电图信号是接收生理信号的一种具体类型）

## 2. 领域模型 (Domain Model)

```plantuml
@startuml

class Patient {
    -String patientId
    -String name
    -Date admissionDate
    +getPatientId() : String
    +getName() : String
}

abstract class VitalSign {
    -String signType
    -Double value
    -Date timestamp
    +getValue() : Double
    +getTimestamp() : Date
}

class Pulse {
    -int beatsPerMinute
}

class Temperature {
    -double celsius
}

class BloodPressure {
    -int systolic
    -int diastolic
}

class ECG {
    -String waveformData
}

class SafetyRange {
    -String signType
    -Double minValue
    -Double maxValue
    +isInRange(value : Double) : boolean
}

class PatientLog {
    -String logId
    -Date logTime
    -String patientId
    +getLogTime() : Date
    +getPatientId() : String
}

class Alert {
    -String alertId
    -String patientId
    -String signType
    -String message
    -Date alertTime
    +getMessage() : String
}

class MonitoringSystem {
    -List<Patient> patients
    +receiveVitalSign(patientId : String, sign : VitalSign)
    +monitorVitalSigns()
    +recordPatientLog()
    +generateReport(patientId : String) : Report
    +sendAlert(alert : Alert)
}

class Nurse {
    -String nurseId
    -String name
    +requestReport(patientId : String)
    +receiveAlert(alert : Alert)
}

' 关系
Patient "1" --> "*" VitalSign : has
VitalSign <|-- Pulse
VitalSign <|-- Temperature
VitalSign <|-- BloodPressure
VitalSign <|-- ECG

Patient "1" --> "*" PatientLog : generates
PatientLog "*" --> "*" VitalSign : contains

Patient "1" --> "*" SafetyRange : has

Patient "1" --> "*" Alert : triggers

MonitoringSystem "1" --> "*" Patient : manages
MonitoringSystem "1" --> "*" VitalSign : receives
MonitoringSystem "1" --> "*" PatientLog : creates
MonitoringSystem "1" --> "*" Alert : generates
MonitoringSystem --> SafetyRange : uses

Nurse --> MonitoringSystem : requests
MonitoringSystem --> Nurse : notifies

@enduml
```

### 领域模型说明

- **Patient（患者）**：表示住院病人，包含患者基本信息
- **VitalSign（生理信号）**：抽象类，表示各种生理信号，包含脉搏、体温、血压、心电图等子类
- **SafetyRange（安全范围）**：由医生规定的生理信号安全阈值范围
- **PatientLog（患者日志）**：定时记录的患者状态信息，包含多个生理信号
- **Alert（警告）**：当生理信号超出安全范围时生成的警告信息
- **MonitoringSystem（监护系统）**：系统核心类，负责接收信号、监测、记录日志、生成报告和发送警告
- **Nurse（护士）**：值班护士，可以请求报告并接收警告信息

## 3. 系统顺序图 (System Sequence Diagram)

### 3.1 接收生理信号场景

```plantuml
@startuml
actor "病人/传感器" as Patient
participant "监护系统" as System

Patient -> System : 发送生理信号(patientId, signType, value)
activate System
System -> System : 接收生理信号
System -> System : 定时记录患者日志
deactivate System
@enduml
```

### 3.2 发出警告信息场景

```plantuml
@startuml
participant "监护系统" as System
actor "护士" as Nurse

activate System
System -> System : 监测生理信号
System -> System : 检查安全范围
alt 超出安全范围
    System -> Nurse : 发出警告信息(patientId, alertType, message)
    activate Nurse
    deactivate Nurse
end
deactivate System
@enduml
```

### 3.3 打印病情报告场景

```plantuml
@startuml
actor "护士" as Nurse
participant "监护系统" as System

Nurse -> System : 请求打印病情报告(patientId)
activate System
System -> System : 生成病情报告
System --> Nurse : 返回报告内容
deactivate System
@enduml
```
