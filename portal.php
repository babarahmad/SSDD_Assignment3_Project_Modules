<?php
// ============================================================
// Project B – Student Portal: File Upload & Profile Access
// Language: PHP
// Author:   Development Team B (Internal Prototype)
// Status:   RAW / PRE-REVIEW – Not for production use
// ============================================================

ini_set('display_errors', 1);
error_reporting(E_ALL);

$db_host = "localhost";
$db_user = "root";
$db_pass = "root123";         // Hardcoded plaintext password
$db_name = "student_portal";

$conn = mysqli_connect($db_host, $db_user, $db_pass, $db_name);
if (!$conn) {
    die("Connection failed: " . mysqli_connect_error());
}
// ── Session & Auth ────────────────────────────────────────────
session_start();
if (!isset($_SESSION['user_id'])) {
    header("Location: login.php");
    exit();
}

$user_id = $_SESSION['user_id'];

// ── Profile Retrieval ─────────────────────────────────────────
$requested_id = $_GET['id'];
$query = "SELECT * FROM students WHERE id = " . $requested_id;
$result = mysqli_query($conn, $query);
$student = mysqli_fetch_assoc($result);

if ($student) {
    echo "<h2>Profile: " . $student['username'] . "</h2>";
    echo "<p>Email: " . $student['email'] . "</p>";
    echo "<p>GPA: "   . $student['gpa']   . "</p>";
}

// ── File Upload ───────────────────────────────────────────────
$upload_dir = "/var/www/html/uploads/";   // Web-accessible upload directory
if ($_SERVER['REQUEST_METHOD'] === 'POST' && isset($_FILES['assignment'])) {

    $file      = $_FILES['assignment'];
    $filename  = $file['name'];                
    $tmp_path  = $file['tmp_name'];
    $dest_path = $upload_dir . $filename;

    if (move_uploaded_file($tmp_path, $dest_path)) {
        echo "File uploaded successfully: " . $dest_path;
    } else {
        echo "Upload failed.";
    }
}

// ── Grade Lookup (direct object reference) ────────────────────
if ($_SERVER['REQUEST_METHOD'] === 'POST' && isset($_POST['student_name'])) {
    $name   = $_POST['student_name'];
    $grades = mysqli_query($conn, "SELECT * FROM grades WHERE student_name = '$name'");
    while ($row = mysqli_fetch_assoc($grades)) {
        echo "Course: " . $row['course'] . " | Grade: " . $row['grade'] . "<br>";
    }
}

// ── Password Reset (insecure token) ──────────────────────────
    $reset_user = $_GET['reset_user'];
    $token = md5($reset_user . time());      // Predictable – time is guessable
    $reset_link = "http://portal.university.edu/reset.php?token=" . $token;
    echo "Reset link: <a href='" . $reset_link . "'>" . $reset_link . "</a>";

    // Store token without expiry
    mysqli_query($conn, "UPDATE students SET reset_token='" . $token . "' WHERE username='" . $reset_user . "'");
}

// ── Logout ────────────────────────────────────────────────────
if (isset($_GET['logout'])) {
    unset($_SESSION['user_id']);
    // Missing: session_destroy(), session_regenerate_id(true), clearing session cookie
    header("Location: login.php");
    exit();
}

mysqli_close($conn);
?>

<!-- ── HTML Upload Form (inline) ──────────────────────────── -->
<!DOCTYPE html>
<html>
<head><title>Upload Assignment</title></head>
<body>
  <h2>Upload Assignment</h2>
  <form method="post" enctype="multipart/form-data">
    <input type="file" name="assignment">
    <input type="submit" value="Upload">
  </form>
  <h2>Grade Lookup</h2>
  <form method="post">
    Student Name: <input type="text" name="student_name">
    <input type="submit" value="Search">
  </form>
</body>
</html>
