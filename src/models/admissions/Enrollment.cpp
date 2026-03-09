#include "Enrollment.h"
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonDocument>

// ProgramEnrollment implementations
ProgramEnrollment ProgramEnrollment::fromJson(const QJsonObject& obj)
{
    ProgramEnrollment enrollment;
    enrollment.id = obj["id"].toInt();
    enrollment.studentId = obj["studentId"].toInt();
    enrollment.intakeProgramId = obj["intakeProgramId"].toInt();
    enrollment.enrolledDate = QDateTime::fromString(obj["enrolledDate"].toString(), Qt::ISODate);
    enrollment.completedDate = QDateTime::fromString(obj["completedDate"].toString(), Qt::ISODate);
    enrollment.status = obj["status"].toString();
    enrollment.certificateIssued = obj["certificateIssued"].toBool();
    enrollment.lastAccessedAt = QDateTime::fromString(obj["lastAccessedAt"].toString(), Qt::ISODate);
    enrollment.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    enrollment.updatedAt = QDateTime::fromString(obj["updatedAt"].toString(), Qt::ISODate);
    return enrollment;
}

QJsonObject ProgramEnrollment::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["studentId"] = studentId;
    obj["intakeProgramId"] = intakeProgramId;
    obj["enrolledDate"] = enrolledDate.toString(Qt::ISODate);
    obj["completedDate"] = completedDate.toString(Qt::ISODate);
    obj["status"] = status;
    obj["certificateIssued"] = certificateIssued;
    obj["lastAccessedAt"] = lastAccessedAt.toString(Qt::ISODate);
    obj["createdAt"] = createdAt.toString(Qt::ISODate);
    obj["updatedAt"] = updatedAt.toString(Qt::ISODate);
    return obj;
}

ProgramEnrollment::Status ProgramEnrollment::statusEnum() const
{
    if (status == "active") return Status::Active;
    if (status == "withdrawn") return Status::Withdrawn;
    if (status == "completed") return Status::Completed;
    if (status == "suspended") return Status::Suspended;
    if (status == "deferred") return Status::Deferred;
    return Status::Active;
}

QString ProgramEnrollment::statusString() const
{
    switch (statusEnum()) {
    case Status::Active: return "Active";
    case Status::Withdrawn: return "Withdrawn";
    case Status::Completed: return "Completed";
    case Status::Suspended: return "Suspended";
    case Status::Deferred: return "Deferred";
    default: return "Unknown";
    }
}

bool ProgramEnrollment::isActive() const
{
    return statusEnum() == Status::Active;
}

bool ProgramEnrollment::isCompleted() const
{
    return statusEnum() == Status::Completed;
}

int ProgramEnrollment::durationDays() const
{
    if (completedDate.isValid()) {
        return enrolledDate.daysTo(completedDate);
    }
    return enrolledDate.daysTo(QDateTime::currentDateTime());
}

// CourseEnrollment implementations
CourseEnrollment CourseEnrollment::fromJson(const QJsonObject& obj)
{
    CourseEnrollment enrollment;
    enrollment.id = obj["id"].toInt();
    enrollment.studentId = obj["studentId"].toInt();
    enrollment.programEnrollmentId = obj["programEnrollmentId"].toInt();
    enrollment.intakeProgramCourseId = obj["intakeProgramCourseId"].toInt();
    enrollment.primaryHubId = obj["primaryHubId"].toInt();
    enrollment.attendanceMode = obj["attendanceMode"].toString();
    enrollment.enrolledDate = QDateTime::fromString(obj["enrolledDate"].toString(), Qt::ISODate);
    enrollment.completedDate = QDateTime::fromString(obj["completedDate"].toString(), Qt::ISODate);
    enrollment.status = obj["status"].toString();
    enrollment.grade = obj["grade"].toString();
    enrollment.gradePoints = obj["gradePoints"].toDouble();
    enrollment.lastAccessedAt = QDateTime::fromString(obj["lastAccessedAt"].toString(), Qt::ISODate);
    enrollment.createdAt = QDateTime::fromString(obj["createdAt"].toString(), Qt::ISODate);
    enrollment.updatedAt = QDateTime::fromString(obj["updatedAt"].toString(), Qt::ISODate);
    return enrollment;
}

QJsonObject CourseEnrollment::toJson() const
{
    QJsonObject obj;
    obj["id"] = id;
    obj["studentId"] = studentId;
    obj["programEnrollmentId"] = programEnrollmentId;
    obj["intakeProgramCourseId"] = intakeProgramCourseId;
    obj["primaryHubId"] = primaryHubId;
    obj["attendanceMode"] = attendanceMode;
    obj["enrolledDate"] = enrolledDate.toString(Qt::ISODate);
    obj["completedDate"] = completedDate.toString(Qt::ISODate);
    obj["status"] = status;
    obj["grade"] = grade;
    obj["gradePoints"] = gradePoints;
    obj["lastAccessedAt"] = lastAccessedAt.toString(Qt::ISODate);
    obj["createdAt"] = createdAt.toString(Qt::ISODate);
    obj["updatedAt"] = updatedAt.toString(Qt::ISODate);
    return obj;
}

CourseEnrollment::Status CourseEnrollment::statusEnum() const
{
    if (status == "enrolled") return Status::Enrolled;
    if (status == "completed") return Status::Completed;
    if (status == "dropped") return Status::Dropped;
    if (status == "failed") return Status::Failed;
    return Status::Enrolled;
}

QString CourseEnrollment::statusString() const
{
    switch (statusEnum()) {
    case Status::Enrolled: return "Enrolled";
    case Status::Completed: return "Completed";
    case Status::Dropped: return "Dropped";
    case Status::Failed: return "Failed";
    default: return "Unknown";
    }
}

bool CourseEnrollment::isEnrolled() const
{
    return statusEnum() == Status::Enrolled;
}

bool CourseEnrollment::isCompleted() const
{
    return statusEnum() == Status::Completed;
}

QString CourseEnrollment::letterGrade() const
{
    if (gradePoints >= 4.0) return "A";
    if (gradePoints >= 3.7) return "A-";
    if (gradePoints >= 3.3) return "B+";
    if (gradePoints >= 3.0) return "B";
    if (gradePoints >= 2.7) return "B-";
    if (gradePoints >= 2.3) return "C+";
    if (gradePoints >= 2.0) return "C";
    if (gradePoints >= 1.7) return "C-";
    if (gradePoints >= 1.3) return "D+";
    if (gradePoints >= 1.0) return "D";
    return "F";
}

bool CourseEnrollment::passed() const
{
    return gradePoints >= 1.0; // D or better
}
