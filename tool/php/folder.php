<?php
class folder
{
    private string $path;
    private $fd;
    public function __construct(string $path, $fd)
    {
        $this->path = $path;
        $this->fd = $fd;
    }
    public function addWatch()
    {
        return inotify_add_watch($this->fd, $this->path, IN_CREATE | IN_DELETE | IN_MODIFY | IN_MOVED_FROM | IN_MOVED_TO | IN_CLOSE_WRITE);
    }
}
