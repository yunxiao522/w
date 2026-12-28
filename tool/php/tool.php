<?php

/**判定给定的目录是否为顶层目录 */
function isTopDir(string $dirPath, string $topPath): bool
{
    return count(explode('/', substr($dirPath, strlen($topPath)))) === 0;
}
