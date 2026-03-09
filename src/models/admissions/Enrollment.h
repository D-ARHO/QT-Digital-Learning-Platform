#ifndef ENROLLMENT_H
#define ENROLLMENT_H

#include <QString>
#include <QDateTime>
#include <QJsonObject>  // Add this
#include <QJsonValue>   // Add this

struct ProgramEnrollment {
    int id = 0;
    int studentId = 0;
    int intakeProgramId = 0;
    QDateTime enrolledDate;
    QDateTime completedDate;
    QString status; // active, withdrawn, completed, suspended, deferred
    bool certificateIssued = false;
    QDateTime lastAccessedAt;
    QDateTime createdAt;
    QDateTime updatedAt;

    bool isValid() const { return id > 0 && studentId > 0; }

    // Move implementations to cpp file
    QJsonObject toJson() const;
    static ProgramEnrollment fromJson(const QJsonObject& obj);

    enum Status { Active, Withdrawn, Completed, Suspended, Deferred };
    Status statusEnum() const;
    QString statusString() const;
    bool isActive() const;
    bool isCompleted() const;
    int durationDays() const;
};

struct CourseEnrollment {
    int id = 0;
    int studentId = 0;
    int programEnrollmentId = 0;
    int intakeProgramCourseId = 0;
    int primaryHubId = 0;
    QString attendanceMode; // in_person, online, hybrid
    QDateTime enrolledDate;
    QDateTime completedDate;
    QString status; // enrolled, completed, dropped, failed
    QString grade;
    double gradePoints = 0.0;
    QDateTime lastAccessedAt;
    QDateTime createdAt;
    QDateTime updatedAt;

    bool isValid() const { return id > 0 && studentId > 0; }

    // Move implementations to cpp file
    QJsonObject toJson() const;
    static CourseEnrollment fromJson(const QJsonObject& obj);

    enum Status { Enrolled, Completed, Dropped, Failed };
    Status statusEnum() const;
    QString statusString() const;
    bool isEnrolled() const;
    bool isCompleted() const;
    QString letterGrade() const;
    bool passed() const;
};

#endif // ENROLLMENT_H
